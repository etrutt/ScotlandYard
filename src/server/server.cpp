#include "server/server.hpp"

#include <algorithm>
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
    std::vector<std::shared_ptr<sockpp::tcp_socket>> sockets;
    {
        std::lock_guard<std::mutex> lock(playersMutex_);
        sockets.reserve(players_.size());
        for (auto &[id, session]: players_) {
            sockets.push_back(session.socket);
        }
        players_.clear();
    }

    for (auto &socket: sockets) {
        if (socket) {
            socket->shutdown();
        }
    }
}

void Server::waitForPlayers() {
    while (running_) {
        sockpp::tcp_socket sock = acceptor_.accept();
        if (!sock) {
            if (!running_) {
                break;
            }
            throw std::runtime_error("Error accepting connection: " + acceptor_.last_error_str());
        }

        int playerIndex = handleNewConnection(std::move(sock));
        std::thread(&Server::processPlayerActions, this, playerIndex).detach();
    }
}

bool Server::areAllPlayersReady() const {
    std::lock_guard<std::mutex> lock(playersMutex_);
    if (players_.empty()) {
        return false;
    }

    for (const auto &[id, session]: players_) {
        if (session.info.state != PlayerState::Ready) {
            return false;
        }
    }
    return true;
}

int Server::handleNewConnection(sockpp::tcp_socket sock) {
    int playerIndex = nextPlayerId_++;
    auto clientSocket = std::make_shared<sockpp::tcp_socket>(std::move(sock));

    WelcomeMessage welcomeMessage(playerIndex);
    clientSocket->write(welcomeMessage.toJson().dump());
    std::cout << "Client " << playerIndex << " connected!" << std::endl;

    char buf[1024];
    ssize_t n = clientSocket->read(buf, sizeof(buf));
    if (n <= 0) {
        throw std::runtime_error("Error reading player name: " + clientSocket->last_error_str());
    }

    std::string receivedData(buf, n);
    nlohmann::json receivedJson = nlohmann::json::parse(receivedData);
    auto nameMessage = Message::fromJson(receivedJson);
    auto *setNameMessage = static_cast<SetNameMessage *>(nameMessage.get());
    std::cout << "Player " << playerIndex << " connected with name: " << setNameMessage->name << std::endl;

    PlayerSession session;
    session.socket = clientSocket;
    session.info.id = playerIndex;
    session.info.name = setNameMessage->name;
    session.info.state = PlayerState::Lobby;
    session.info.role = PlayerRole::None;

    {
        std::lock_guard<std::mutex> lock(playersMutex_);
        players_.emplace(playerIndex, std::move(session));
    }

    broadcastPlayerList();

    return playerIndex;
}

void Server::processPlayerActions(int playerIndex) {
    auto socket = getPlayerSocket(playerIndex);
    if (!socket) {
        return;
    }

    while (running_) {
        try {
            char buf[1024];
            ssize_t n = socket->read(buf, sizeof(buf));
            if (n <= 0) {
                handleDisconnect(playerIndex);
                break;
            }

            std::string message(buf, n);
            nlohmann::json messageJson = nlohmann::json::parse(message);
            auto parsedMessage = Message::fromJson(messageJson);

            switch (parsedMessage->getMessageType()) {
                case MessageType::READY: {
                    if (setPlayerState(playerIndex, PlayerState::Ready)) {
                        broadcastPlayerList();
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
                case MessageType::ROLE_PREFERENCE: {
                    auto *rolePreference = static_cast<RolePreferenceMessage *>(parsedMessage.get());
                    {
                        std::lock_guard<std::mutex> lock(playersMutex_);
                        auto it = players_.find(playerIndex);
                        if (it != players_.end()) {
                            it->second.info.role = rolePreference->role;
                        }
                    }
                    broadcastPlayerList();
                    break;
                }
                default:
                    std::cerr << "Unhandled message type from player " << playerIndex << std::endl;
                    break;
            }
        } catch (const std::exception &ex) {
            std::cerr << "Error handling action from player " << playerIndex << ": " << ex.what() << std::endl;
            handleDisconnect(playerIndex);
            break;
        }
    }
}

void Server::startGame() {
    std::vector<std::shared_ptr<sockpp::tcp_socket>> sockets;
    {
        std::lock_guard<std::mutex> lock(playersMutex_);
        sockets.reserve(players_.size());
        for (auto &[id, session]: players_) {
            session.info.state = PlayerState::InGame;
            sockets.push_back(session.socket);
        }
    }

    GameStartNotificationMessage startMessage("Game started.");
    const std::string payload = startMessage.toJson().dump();
    for (const auto &client: sockets) {
        if (client) {
            client->write(payload);
        }
    }

    broadcastPlayerList();
    std::cout << "All players are ready. Starting game..." << std::endl;
}

void Server::broadcastPlayerList() {
    std::vector<PlayerInfo> snapshot;
    std::vector<std::shared_ptr<sockpp::tcp_socket>> sockets;
    {
        std::lock_guard<std::mutex> lock(playersMutex_);
        snapshot.reserve(players_.size());
        sockets.reserve(players_.size());
        for (const auto &[id, session]: players_) {
            snapshot.push_back(session.info);
            sockets.push_back(session.socket);
        }
    }

    std::sort(snapshot.begin(), snapshot.end(),
              [](const PlayerInfo &lhs, const PlayerInfo &rhs) { return lhs.id < rhs.id; });

    PlayerListUpdateMessage playerListMessage(snapshot);
    const std::string payload = playerListMessage.toJson().dump();
    for (const auto &socket: sockets) {
        if (socket) {
            socket->write(payload);
        }
    }
}

bool Server::setPlayerState(int playerId, PlayerState state) {
    std::lock_guard<std::mutex> lock(playersMutex_);
    auto it = players_.find(playerId);
    if (it == players_.end()) {
        return false;
    }
    it->second.info.state = state;
    return true;
}

std::shared_ptr<sockpp::tcp_socket> Server::getPlayerSocket(int playerIndex) const {
    std::lock_guard<std::mutex> lock(playersMutex_);
    auto it = players_.find(playerIndex);
    if (it == players_.end()) {
        return nullptr;
    }
    return it->second.socket;
}

void Server::handleDisconnect(int playerIndex) {
    std::shared_ptr<sockpp::tcp_socket> socket;
    std::string playerName;
    {
        std::lock_guard<std::mutex> lock(playersMutex_);
        auto it = players_.find(playerIndex);
        if (it == players_.end()) {
            return;
        }
        socket = it->second.socket;
        playerName = it->second.info.name;
        players_.erase(it);
    }

    if (socket) {
        socket->shutdown();
    }

    std::cout << "Client " << playerIndex;
    if (!playerName.empty()) {
        std::cout << " (" << playerName << ")";
    }
    std::cout << " disconnected." << std::endl;

    broadcastPlayerList();
}
