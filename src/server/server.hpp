#ifndef SERVER_HPP
#define SERVER_HPP

#include <sockpp/tcp_acceptor.h>
#include <sockpp/tcp_socket.h>

#include <memory>
#include <string>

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

    int port_;
    std::string serverAddress_;
    sockpp::tcp_acceptor acceptor_;
    bool running_ = true;
    int nextPlayerId_ = 0;

    LobbyManager lobbyManager_;
    ChatService chatService_;
    std::unique_ptr<GameSession> activeGame_;
};

#endif // SERVER_HPP
