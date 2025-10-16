#ifndef SERVER_HPP
#define SERVER_HPP

#include <sockpp/tcp_acceptor.h>
#include <sockpp/tcp_socket.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <mutex>

#include "server/ChatService.hpp"
#include "server/LobbyManager.hpp"
#include "shared/messages.hpp"

class GameSession;

class Server {
public:
    Server(std::string serverAddress, int port);
    ~Server();

    void start();
    void stop();
    void waitForPlayers();

private:
    int handleNewConnection(sockpp::tcp_socket sock);
    void processPlayerActions(int playerIndex);
    void startGame();
    void broadcastPlayerList();
    void handleDisconnect(int playerIndex);
    std::shared_ptr<PlayerInfo> registerPlayer(int playerId, const std::string &name);
    void unregisterPlayer(int playerId);

    int port_;
    std::string serverAddress_;
    sockpp::tcp_acceptor acceptor_;
    bool running_ = true;
    int nextPlayerId_ = 0;

    LobbyManager lobbyManager_;
    ChatService chatService_;
    std::unique_ptr<GameSession> activeGame_;
    mutable std::mutex playerInfosMutex_;
    std::unordered_map<int, std::shared_ptr<PlayerInfo>> playerInfos_;
};

#endif // SERVER_HPP
