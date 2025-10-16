#include "server/server.hpp"

#include <algorithm>
#include <iostream>
#include <mutex>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <thread>
#include <vector>

#include "server/GameSession.hpp"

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
    auto sessions = lobbyManager_.releaseAllPlayers();
    for (auto &session: sessions) {
        if (session.socket) {
            session.socket->shutdown();
        }
        if (session.info) {
            unregisterPlayer(session.info->id);
        }
    }

    activeGame_.reset();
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

    auto playerInfo = registerPlayer(playerIndex, setNameMessage->name);

    lobbyManager_.addPlayer(playerInfo, clientSocket);

    broadcastPlayerList();

    return playerIndex;
}

void Server::processPlayerActions(int playerIndex) {
    auto socket = lobbyManager_.socketFor(playerIndex);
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
                    if (lobbyManager_.setPlayerState(playerIndex, PlayerState::Ready)) {
                        broadcastPlayerList();
                    }
                    break;
                }
                case MessageType::START_GAME: {
                    if (lobbyManager_.areAllPlayersReady()) {
                        startGame();
                    } else {
                        std::cerr << "Start Game request denied: Not all players are ready" << std::endl;
                    }
                    break;
                }
                case MessageType::ROLE_PREFERENCE: {
                    auto *rolePreference = static_cast<RolePreferenceMessage *>(parsedMessage.get());
                    if (lobbyManager_.setPlayerRole(playerIndex, rolePreference->role)) {
                        broadcastPlayerList();
                    }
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
    lobbyManager_.setAllPlayersState(PlayerState::InGame);
    auto playerInfos = lobbyManager_.snapshotPlayerInfos();
    auto sockets = lobbyManager_.snapshotPlayerSockets();

    activeGame_ = std::make_unique<GameSession>(playerInfos);

    GameStartNotificationMessage startMessage("Game started.");
    const std::string payload = startMessage.toJson().dump();
    for (const auto &client: sockets) {
        if (client) {
            client->write(payload);
        }
    }

    broadcastPlayerList();
    std::cout << "All players are ready. Starting game..." << std::endl;
    activeGame_->start();
}

void Server::broadcastPlayerList() {
    auto infoPointers = lobbyManager_.snapshotPlayerInfos();
    std::vector<PlayerInfo> snapshot;
    snapshot.reserve(infoPointers.size());
    for (const auto &infoPtr: infoPointers) {
        if (infoPtr) {
            snapshot.push_back(*infoPtr);
        }
    }
    auto sockets = lobbyManager_.snapshotPlayerSockets();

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

void Server::handleDisconnect(int playerIndex) {
    auto releasedSession = lobbyManager_.removePlayer(playerIndex);
    if (!releasedSession.has_value()) {
        return;
    }

    if (releasedSession->socket) {
        releasedSession->socket->shutdown();
    }

    std::cout << "Client " << playerIndex;
    if (releasedSession->info && !releasedSession->info->name.empty()) {
        std::cout << " (" << releasedSession->info->name << ")";
    }
    std::cout << " disconnected." << std::endl;

    unregisterPlayer(playerIndex);

    broadcastPlayerList();
}

std::shared_ptr<PlayerInfo> Server::registerPlayer(int playerId, const std::string &name) {
    auto playerInfo = std::make_shared<PlayerInfo>();
    playerInfo->id = playerId;
    playerInfo->name = name;
    playerInfo->state = PlayerState::Lobby;
    playerInfo->role = PlayerRole::None;
    std::lock_guard<std::mutex> lock(playerInfosMutex_);
    playerInfos_[playerId] = playerInfo;
    return playerInfo;
}

void Server::unregisterPlayer(int playerId) {
    std::lock_guard<std::mutex> lock(playerInfosMutex_);
    playerInfos_.erase(playerId);
}
