#include "server/server.hpp"

#include <iostream>
#include <stdexcept>
#include <thread>

Server::Server(std::string serverAddress, int port) :
    serverAddress_(std::move(serverAddress)), port_(port), acceptor_(sockpp::inet_address(serverAddress_, port_)) {
    if (!acceptor_) {
        throw std::runtime_error("Error creating the server: " + acceptor_.last_error_str());
    }
}

Server::~Server() { stop(); }

void Server::start() {
    std::cout << "Server started, waiting for connections..." << std::endl;
    waitForPlayers();
}

void Server::stop() {
    running_ = false;
    acceptor_.shutdown();

    for (auto &[playerIndex, client]: clients_) {
        client->shutdown();
    }
    clients_.clear();
}

void Server::waitForPlayers() {
    int playerCounter = 0;

    while (running_) {
        sockpp::tcp_socket sock = acceptor_.accept();
        if (!sock) {
            throw std::runtime_error("Error accepting connection: " + acceptor_.last_error_str());
        }

        int playerIndex = handleNewConnection(std::move(sock), playerCounter);
        std::thread(&Server::processPlayerActions, this, playerIndex).detach();
        handlePostConnection(playerIndex);
    }
}

void Server::markPlayerReady(int playerId) { playerReadyStatus_[playerId] = true; }

bool Server::areAllPlayersReady() const {
    if (playerReadyStatus_.empty()) {
        return false;
    }

    for (const auto &[playerId, isReady]: playerReadyStatus_) {
        if (!isReady) {
            return false;
        }
    }
    return true;
}

int Server::handleNewConnection(sockpp::tcp_socket sock, int &playerCounter) {
    int playerIndex = playerCounter++;
    clients_[playerIndex] = std::make_unique<sockpp::tcp_socket>(std::move(sock));

    WelcomeMessage welcomeMessage(playerIndex);
    clients_[playerIndex]->write(welcomeMessage.toJson().dump());
    std::cout << "Client " << playerIndex << " connected!" << std::endl;

    char buf[1024];
    ssize_t n = clients_[playerIndex]->read(buf, sizeof(buf));
    if (n <= 0) {
        throw std::runtime_error("Error reading player name: " + clients_[playerIndex]->last_error_str());
    }

    std::string receivedData(buf, n);
    nlohmann::json receivedJson = nlohmann::json::parse(receivedData);
    auto nameMessage = Message::fromJson(receivedJson);
    auto *setNameMessage = static_cast<SetNameMessage *>(nameMessage.get());
    std::cout << "Player " << playerIndex << " connected with name: " << setNameMessage->name << std::endl;

    if (static_cast<size_t>(playerIndex) >= playerNames_.size()) {
        playerNames_.resize(playerIndex + 1);
    }
    playerNames_[playerIndex] = setNameMessage->name;
    playerReadyStatus_[playerIndex] = false;

    return playerIndex;
}

void Server::processPlayerActions(int playerIndex) {
    while (running_) {
        try {
            char buf[1024];
            ssize_t n = clients_[playerIndex]->read(buf, sizeof(buf));
            if (n <= 0) {
                break;
            }

            std::string message(buf, n);
            nlohmann::json messageJson = nlohmann::json::parse(message);
            auto parsedMessage = Message::fromJson(messageJson);

            switch (parsedMessage->getMessageType()) {
                case MessageType::READY: {
                    markPlayerReady(playerIndex);

                    std::vector<PlayerInfo> players;
                    for (size_t index = 0; index < playerNames_.size(); ++index) {
                        PlayerInfo playerInfo;
                        playerInfo.name = playerNames_[index];
                        playerInfo.ready = playerReadyStatus_[index];
                        players.push_back(playerInfo);
                    }

                    PlayerListUpdateMessage playerListMessage(players);
                    for (const auto &[index, client]: clients_) {
                        client->write(playerListMessage.toJson().dump());
                    }
                    break;
                }
                case MessageType::START_GAME: {
                    if (areAllPlayersReady()) {
                        startGame();
                    } else {
                        std::cerr << "Start Game request denied: Not all players are ready" << std::endl;
                    }
                    break;
                }
                default:
                    std::cerr << "Unhandled message type from player " << playerIndex << std::endl;
                    break;
            }
        } catch (const std::exception &ex) {
            std::cerr << "Error handling action from player " << playerIndex << ": " << ex.what() << std::endl;
            break;
        }
    }
}

void Server::handlePostConnection(int playerIndex) {
    (void) playerIndex;
    std::vector<PlayerInfo> players;
    for (size_t index = 0; index < playerNames_.size(); ++index) {
        if (playerNames_[index].empty()) {
            continue;
        }
        PlayerInfo playerInfo;
        playerInfo.name = playerNames_[index];
        playerInfo.ready = playerReadyStatus_[index];
        players.push_back(playerInfo);
    }

    PlayerListUpdateMessage playerListMessage(players);
    for (const auto &[index, client]: clients_) {
        client->write(playerListMessage.toJson().dump());
    }
}

void Server::startGame() {
    GameStartNotificationMessage startMessage("Game started.");
    for (const auto &[playerIndex, client]: clients_) {
        client->write(startMessage.toJson().dump());
    }
    std::cout << "All players are ready. Starting game..." << std::endl;
}
