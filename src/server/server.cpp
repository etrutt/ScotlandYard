#include "server/server.hpp"

#include <algorithm>
#include <iostream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <thread>
#include <vector>

#include "server/game_session.hpp"

Server::Server(std::string serverAddress, int port) :
    serverAddress_(std::move(serverAddress)), port_(port), acceptor_(sockpp::inet_address(serverAddress_, port_)),
    playerDirectory_(), lobbyManager_(playerDirectory_) {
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

        int playerId = handleNewConnection(std::move(sock));
        std::thread(&Server::processPlayerActions, this, playerId).detach();
    }
}

int Server::handleNewConnection(sockpp::tcp_socket sock) {
    int playerId = nextPlayerId_++;
    auto clientSocket = std::make_shared<sockpp::tcp_socket>(std::move(sock));
    std::cout << "Client " << playerId << " connected!" << std::endl;

    WelcomeMessage welcomeMessage(playerId);
    clientSocket->write(welcomeMessage.toJson().dump() + "\n");
    std::cout << "[SEND] Welcome message" << std::endl;

    char buf[1024];
    // Handshake reads the complete SetName payload in a single call.
    ssize_t n = clientSocket->read(buf, sizeof(buf));
    if (n <= 0) {
        throw std::runtime_error("Error reading player name: " + clientSocket->last_error_str());
    }

    std::string receivedData(buf, n);
    nlohmann::json receivedJson = nlohmann::json::parse(receivedData);
    auto nameMessage = Message::fromJson(receivedJson);
    auto *setNameMessage = static_cast<SetNameMessage *>(nameMessage.get());
    std::cout << "[RECV] SetNameMessage from " << playerId << " with name: " << setNameMessage->name << std::endl;

    lobbyManager_.registerPlayer(playerId, setNameMessage->name, clientSocket);

    broadcastPlayerList();

    return playerId;
}

void Server::processPlayerActions(int playerId) {
    auto socket = lobbyManager_.socketFor(playerId);
    if (!socket) {
        return;
    }

    std::string recvBuffer;
    while (running_) {
        try {
            char buf[1024];
            // Each read expects a full JSON payload (current protocol framing).
            ssize_t n = socket->read(buf, sizeof(buf));
            if (n <= 0) {
                handleDisconnect(playerId);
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

                nlohmann::json messageJson = nlohmann::json::parse(message);
                auto parsedMessage = Message::fromJson(messageJson);

                switch (parsedMessage->getMessageType()) {
                    case MessageType::READY: {
                        std::cout << "[RECV] ReadyMessage" << std::endl;
                        auto info = lobbyManager_.getPlayerInfo(playerId);
                        if (!info.has_value() || info->state == PlayerState::InGame) {
                            break;
                        }
                        const auto target = info->state == PlayerState::Ready ? PlayerState::Lobby : PlayerState::Ready;
                        if (lobbyManager_.setPlayerState(playerId, target)) {
                            broadcastPlayerList();
                        }
                        break;
                    }
                    case MessageType::START_GAME: {
                        std::cout << "[RECV] StartGameMessage" << std::endl;
                        if (lobbyManager_.areAllPlayersReady()) {
                            startGame();
                        } else {
                            std::cerr << "Start Game request denied: Not all players are ready" << std::endl;
                        }
                        break;
                    }
                    case MessageType::ROLE_PREFERENCE: {
                        std::cout << "[RECV] RolePreferenceMessage" << std::endl;
                        auto *rolePreference = static_cast<RolePreferenceMessage *>(parsedMessage.get());
                        if (lobbyManager_.setPlayerRole(playerId, rolePreference->role)) {
                            broadcastPlayerList();
                        }
                        break;
                    }
                    case MessageType::SEND_CHAT: {
                        std::cout << "[RECV] SendChatMessage" << std::endl;
                        // TODO implement
                        if (!activeGame_) {
                            break;
                        }

                        auto info = lobbyManager_.getPlayerInfo(playerId);
                        if (!info.has_value() || info->state != PlayerState::InGame) {
                            break;
                        }
                        auto *message = static_cast<SendChatMessage *>(parsedMessage.get());
                        activeGame_->processChatMessage(playerId, message->message);

                        const ChatEntry &newMsg = activeGame_->chatLog().back();
                        broadcastChat(newMsg);
                        break;
                    }
                    case MessageType::SUBMIT_MOVE: {
                        std::cout << "[RECV] SubmitMoveMessage" << std::endl;
                        if (!activeGame_) {
                            break;
                        }

                        auto info = lobbyManager_.getPlayerInfo(playerId);
                        if (!info.has_value() || info->state != PlayerState::InGame) {
                            break;
                        }
                        std::string errorMsg;
                        auto *move = static_cast<SubmitMoveMessage *>(parsedMessage.get());
                        bool valid = activeGame_->applyMove(playerId, move->ticket, move->destination, &errorMsg);
                        if (valid) {
                            broadcastGameState();
                            // Game might have ended inside broadcastGameState(); bail out before accessing the state.
                            if (!activeGame_) {
                                break;
                            }
                            if (!errorMsg.empty()) {
                                broadcastHelp(errorMsg);
                            }
                            std::string helpMessage;
                            auto info = lobbyManager_.getPlayerInfo(activeGame_->state().currentPlayerId);
                            if (!info.has_value()) {
                                break;
                            }
                            helpMessage = "It is " + info->name + "'s turn";
                            broadcastHelp(helpMessage);
                        } else {
                            sendErrorMsg(playerId, errorMsg);
                            std::cout << "Invalid move from player " << playerId << std::endl;
                        }
                        break;
                    }
                    case MessageType::DOUBLE_MOVE: {
                        std::cout << "[RECV] DoubleMoveMessage" << std::endl;
                        if (!activeGame_) {
                            break;
                        }

                        auto info = lobbyManager_.getPlayerInfo(playerId);
                        if (!info.has_value() || info->state != PlayerState::InGame) {
                            break;
                        }
                        std::string errorMsg;
                        bool valid = activeGame_->doubleMove(playerId, &errorMsg);
                        if (valid) {
                            broadcastGameState();
                            errorMsg = "Mr. X used a double Move, it is now twice his turn.";
                            broadcastHelp(errorMsg);
                        } else {
                            sendErrorMsg(playerId, errorMsg);
                            std::cout << "Invalid double move from player " << playerId << std::endl;
                        }
                        break;
                    }
                    case MessageType::SET_EDITION: {
                        if (activeGame_) {
                            break;
                        }
                        std::cout << "[RECV] SetEditionMessage" << std::endl;
                        auto *editionMessage = static_cast<SetEditionMessage *>(parsedMessage.get());

                        updateEdition(editionMessage->newGameEdition);
                        serverGameEdition_ = editionMessage->newGameEdition;
                        break;
                    }


                    default:
                        std::cerr << "Unhandled message type from player " << playerId << std::endl;
                        break;
                }
            }
        } catch (const std::exception &ex) {
            std::cerr << "Error handling action from player " << playerId << ": " << ex.what() << std::endl;
            handleDisconnect(playerId);
            break;
        }
    }
}

void Server::startGame() {
    lobbyManager_.setAllPlayersState(PlayerState::InGame);

    auto playerInfos = lobbyManager_.snapshotPlayerInfos();

    activeGame_ = std::make_unique<GameSession>(playerInfos);
    activeGame_->start(serverGameEdition_);

    GameStartNotificationMessage startMessage(activeGame_->state());
    const std::string payload = startMessage.toJson().dump();
    for (const auto &socket: gameClientSockets()) {
        if (socket) {

            socket->write(payload + "\n");
        }
    }
    std::cout << "[SEND] GameStartNotificationMessage" << std::endl;
}

void Server::broadcastPlayerList() {
    auto sockets = snapshotSockets(); // Prevents holding lobby state while writing to clients.
    auto snapshot = lobbyManager_.snapshotPlayerInfos();

    std::sort(snapshot.begin(), snapshot.end(),
              [](const PlayerInfo &lhs, const PlayerInfo &rhs) { return lhs.id < rhs.id; });

    PlayerListUpdateMessage playerListMessage(snapshot);
    const std::string payload = playerListMessage.toJson().dump();
    for (const auto &socket: sockets) {
        if (socket) {
            socket->write(payload + "\n");
        }
    }
    std::cout << "[SEND] PlayerListUpdateMessage" << std::endl;
}

void Server::broadcastGameState() {
    if (!activeGame_) {
        return;
    }

    auto sockets = gameClientSockets();

    GameStateUpdateMessage updateMessage(activeGame_->state());
    const std::string payload = updateMessage.toJson().dump();
    for (const auto &socket: sockets) {
        if (socket) {
            socket->write(payload + "\n");
        }
    }
    std::cout << "[SEND] GameStateUpdateMessage" << std::endl;
    endGameIfOver();
}

void Server::broadcastChat(const ChatEntry &entry) {
    if (!activeGame_) {
        return;
    }

    auto sockets = gameClientSockets();
    BroadcastChatMessage updateChat(entry);
    const std::string payload = updateChat.toJson().dump();

    for (const auto &socket: sockets) {
        if (socket) {
            socket->write(payload + "\n");
        }
    }
    std::cout << "[SEND] BroadcastChatMessage" << std::endl;
}

void Server::broadcastHelp(const std::string &text) {
    if (!activeGame_) {
        return;
    }

    auto sockets = gameClientSockets();
    HelpMessage help(text);
    const std::string payload = help.toJson().dump();

    for (const auto &socket: sockets) {
        if (socket) {
            socket->write(payload + "\n");
        }
    }
    std::cout << "[SEND] BroadcastHelp" << std::endl;
}

void Server::handleDisconnect(int playerId) {
    auto playerInfo = lobbyManager_.getPlayerInfo(playerId);
    auto releasedConnection = lobbyManager_.removePlayer(playerId);
    if (!releasedConnection.has_value()) {
        return;
    }

    if (releasedConnection->socket) {
        releasedConnection->socket->shutdown();
    }

    if (activeGame_) {
        activeGame_->removePlayer(playerId);
        broadcastGameState();
    }

    std::cout << "Client " << playerId;
    if (playerInfo.has_value() && !playerInfo->name.empty()) {
        std::cout << " (" << playerInfo->name << ")";
    }
    std::cout << " disconnected." << std::endl;

    broadcastPlayerList();
}

std::vector<std::shared_ptr<sockpp::tcp_socket>> Server::snapshotSockets() const {
    auto connections = lobbyManager_.snapshotConnections(); // Work on a copy to avoid locking while iterating.
    std::vector<std::shared_ptr<sockpp::tcp_socket>> sockets;
    sockets.reserve(connections.size());
    for (const auto &entry: connections) {
        sockets.push_back(entry.socket); // Retain shared ownership so callers can detect write failures.
    }
    return sockets;
}

std::vector<std::shared_ptr<sockpp::tcp_socket>> Server::gameClientSockets() const {
    auto connections = lobbyManager_.snapshotConnections();
    auto infos = lobbyManager_.snapshotPlayerInfos();

    std::vector<std::shared_ptr<sockpp::tcp_socket>> sockets;
    sockets.reserve(connections.size());

    const std::size_t count = std::min(connections.size(), infos.size());
    for (std::size_t i = 0; i < count; ++i) {
        if (infos[i].state == PlayerState::InGame) {
            sockets.push_back(connections[i].socket);
        }
    }
    return sockets;
}

void Server::sendErrorMsg(int playerId, const std::string &text) {
    if (!activeGame_) {
        return;
    }
    auto socket = lobbyManager_.socketFor(playerId);
    if (!socket) {
        return;
    }

    ErrorMessage message(text);
    const std::string payload = message.toJson().dump() + "\n";
    socket->write(payload);
    std::cout << "[SEND] ErrorMessage" << std::endl;
}

void Server::endGameIfOver() {
    if (!activeGame_) {
        return;
    }
    const auto &state = activeGame_->state();
    if (state.gameOver == GameOver::None) {
        return;
    }

    auto sockets = gameClientSockets();

    std::string winnerStr = state.gameOver == GameOver::Detectives ? "Detectives" : "Mr X";
    std::string reasonStr = !state.gameOverReason.empty() ? state.gameOverReason : (winnerStr + " win");

    GameEndMessage endMessage;
    endMessage.winner = winnerStr;
    endMessage.reason = reasonStr;
    endMessage.history = state.travelLog;
    const std::string payload = endMessage.toJson().dump() + "\n";

    for (const auto &socket: sockets) {
        if (socket) {
            socket->write(payload);
        }
    }
    std::cout << "[SEND] GameEndMessage" << std::endl;

    ChatEntry chat;
    chat.senderId = -1;
    chat.senderName = "Server";
    chat.text = reasonStr;
    BroadcastChatMessage chatMessage(chat);
    const std::string chatPayload = chatMessage.toJson().dump() + "\n";
    for (const auto &socket: sockets) {
        if (socket) {
            socket->write(chatPayload);
        }
    }

    lobbyManager_.setAllPlayersState(PlayerState::Lobby);
    activeGame_.reset();
    broadcastPlayerList();
}


void Server::updateEdition(GameEdition newGameEdition) {

    auto sockets = snapshotSockets();
    UpdateEditionMessage message(newGameEdition);
    const std::string payload = message.toJson().dump() + "\n";

    for (const auto &socket: sockets) {
        if (socket) {
            socket->write(payload);
        }
    }

    std::cout << "[SEND] updateEdition" << std::endl;
}
