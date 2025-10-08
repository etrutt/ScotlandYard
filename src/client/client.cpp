#include "client/client.hpp"

#include <sockpp/tcp_connector.h>

#include <functional>
#include <iostream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <thread>

#include "shared/messages.hpp"

Client::Client(const std::string &serverAddress, int port, std::string playerName) {
    connection = sockpp::tcp_connector({serverAddress, static_cast<in_port_t>(port)});
    if (!connection) {
        throw std::runtime_error("Failed to connect to the server");
    }

    char buf[1024];
    ssize_t n = connection.read(buf, sizeof(buf));
    if (n > 0) {
        std::string message(buf, n);
        nlohmann::json welcomeJson = nlohmann::json::parse(message);
        auto welcomeMessage = Message::fromJson(welcomeJson);
        auto *welcome = static_cast<WelcomeMessage *>(welcomeMessage.get());
        playerIndex = welcome->playerIndex;
    }

    listenerThread = std::thread(&Client::ServerListener, this);

    sendName(playerName);
}

Client::~Client() {
    running = false;
    if (listenerThread.joinable()) {
        listenerThread.join();
    }
}

void Client::ServerListener() {
    char buf[4096];
    while (running) {
        try {
            ssize_t n = connection.read(buf, sizeof(buf));
            if (n <= 0) {
                notifyUpdate("");
                break;
            }

            std::string message(buf, n);
            nlohmann::json receivedJson = nlohmann::json::parse(message);
            handleServerMessage(receivedJson);
        } catch (const std::exception &ex) {
            std::cerr << "Exception in ServerListener: " << ex.what() << std::endl;
            break;
        }
    }

    running = false;
}

void Client::handleServerMessage(const nlohmann::json &message) {
    try {
        auto parsedMessage = Message::fromJson(message);
        MessageType messageType = parsedMessage->getMessageType();

        switch (messageType) {
            case MessageType::PLAYER_LIST_UPDATE: {
                auto *playerListMessage = static_cast<PlayerListUpdateMessage *>(parsedMessage.get());

                playerList_.clear();
                for (const auto &playerInfo: playerListMessage->players) {
                    PlayerStatus player;
                    player.id = playerInfo.id;
                    player.name = playerInfo.name;
                    player.state = playerInfo.state;
                    player.role = playerInfo.role;
                    playerList_.push_back(player);
                }

                notifyUpdate(message.dump());
                break;
            }
            case MessageType::GAME_START_NOTIFICATION:
                notifyUpdate(message.dump());
                break;
            case MessageType::WELCOME:
            case MessageType::SET_NAME:
            case MessageType::READY:
            case MessageType::START_GAME:
                std::cerr << "Unexpected message type from server: " << static_cast<int>(messageType) << std::endl;
                break;
        }
    } catch (const std::exception &ex) {
        std::cerr << "Error handling server message: " << ex.what() << std::endl;
    }
}

void Client::notifyUpdate(const std::string &message) {
    if (updateCallback) {
        updateCallback(message);
    } else {
        pendingMessage = message;
    }
}

std::vector<PlayerStatus> Client::getPlayerList() const { return playerList_; }

bool Client::areAllPlayersReady() const {
    for (const auto &player: playerList_) {
        if (player.state != PlayerState::Ready) {
            return false;
        }
    }
    return !playerList_.empty();
}

void Client::sendAction(nlohmann::json &actionJson) {
    std::string message = actionJson.dump();
    if (connection.write(message) != message.size()) {
        throw std::runtime_error("Failed to send action to server");
    }
}

void Client::setUpdateCallback(std::function<void(const std::string &)> callback) {
    updateCallback = callback;

    if (!pendingMessage.empty()) {
        updateCallback(pendingMessage);
        pendingMessage.clear();
    }
}

void Client::sendName(const std::string &name) {
    SetNameMessage message(name);
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

int Client::getPlayerIndex() const { return playerIndex; }

void Client::sendRolePreference(PlayerRole selectedRole) {
    RolePreferenceMessage message(selectedRole);
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

void Client::sendReady() {
    ReadyMessage message;
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

void Client::sendStartGame() {
    StartGameMessage message;
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}
