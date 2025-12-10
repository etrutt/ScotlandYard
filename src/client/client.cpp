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
        playerId = welcome->player_id;
    }

    listenerThread = std::thread(&Client::listenForServerMessages, this);

    sendName(playerName);
}

Client::~Client() {
    running = false;
    // Unblock the listener thread's blocking read before joining
    connection.shutdown();
    connection.close();
    if (listenerThread.joinable()) {
        listenerThread.join();
    }
}

void Client::listenForServerMessages() {
    char buf[4096];
    std::string recvBuffer;
    while (running) {
        try {
            ssize_t n = connection.read(buf, sizeof(buf));
            if (n <= 0) {
                notifyUpdate("");
                break;
            }

            recvBuffer.append(buf, n);
            std::size_t pos = 0;
            while ((pos = recvBuffer.find('\n')) != std::string::npos) {
                std::string message = recvBuffer.substr(0, pos);
                recvBuffer.erase(0, pos + 1);
                if (message.empty()) {
                    continue;
                }
                nlohmann::json receivedJson = nlohmann::json::parse(message);
                handleServerMessage(receivedJson);
            }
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
                playerList_ = playerListMessage->players;
                notifyUpdate(message.dump());

                break;
            }
            case MessageType::GAME_START_NOTIFICATION: {
                auto *state = static_cast<GameStartNotificationMessage *>(parsedMessage.get());
                std::cout << message.dump() << std::endl;
                notifyUpdate(message.dump());

                break;
            }
            case MessageType::GAME_STATE_UPDATE: {
                auto *state = static_cast<GameStateUpdateMessage *>(parsedMessage.get());
                // Dump message for testing purposes
                // TODO: Remove once testing is over
                std::cout << message.dump() << std::endl;
                notifyUpdate(message.dump());

                break;
            }

            case MessageType::GAME_END:
            case MessageType::BROADCAST_CHAT: {
                notifyUpdate(message.dump());
                break;
            }
            case MessageType::WELCOME: {
                auto *welcome = static_cast<WelcomeMessage *>(parsedMessage.get());
                playerId = welcome->player_id;
                notifyUpdate(message.dump());
                break;
            }
            case MessageType::ERROR:{
                notifyUpdate(message.dump());
                break;
            }
            case MessageType::UPDATE_EDITION: {
                auto *updatedEdition = static_cast<UpdateEditionMessage*>(parsedMessage.get());

                tempEdition_ = updatedEdition->selectedGameEdition;
                notifyUpdate(message.dump());
                std::cout<< "client received updated game Edition"<< std::endl;
                break;
            }
            case MessageType::HELP:
                notifyUpdate(message.dump());
                break;

            default:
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

std::vector<PlayerInfo> Client::getPlayerList() const { return playerList_; }

bool Client::areAllPlayersReady() const {
    if (playerList_.size() < 2 || playerList_.size() > 6) {
        return false;
    }

    for (const auto &player: playerList_) {
        if (player.state != PlayerState::Ready) {
            return false;
        }
    }
    return !playerList_.empty();
}

void Client::sendAction(nlohmann::json &actionJson) {
    std::string message = actionJson.dump();
    message.push_back('\n'); // newline frames messages so multiple can share one TCP read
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

int Client::getPlayerId() const { return playerId; }

void Client::sendRolePreference(PlayerRole selectedRole) {
    RolePreferenceMessage message(selectedRole);
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

void Client::toggleReady() {
    ReadyMessage message;
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

void Client::sendStartGame() {
    StartGameMessage message;
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

void Client::sendChat(const std::string &text) {
    SendChatMessage message(text);
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

void Client::submitMove(TicketType ticket, int destination) {
    SubmitMoveMessage message;
    message.player_id = playerId;
    message.ticket = ticket;
    message.destination = destination;
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

void Client::submitDoubleMove() {
    DoubleMoveMessage message;
    message.player_id = playerId;
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}
void Client::sendNewEdition(GameEdition selectedGameEdition){
    SetEditionMessage message;
    message.newGameEdition = selectedGameEdition;
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

void Client::setTempEdition(GameEdition temp){
    tempEdition_ = temp;
}
GameEdition Client::getTempEdition(){
    return tempEdition_;
}
