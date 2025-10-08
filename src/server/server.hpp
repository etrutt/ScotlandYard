#ifndef SERVER_HPP
#define SERVER_HPP

#include <sockpp/tcp_acceptor.h>
#include <sockpp/tcp_socket.h>

#include <memory>
#include <mutex>
#include <nlohmann/json.hpp>
#include <unordered_map>
#include <vector>

#include "shared/messages.hpp"

class Server {
public:
    Server(std::string serverAddress, int port);
    ~Server();

    void start();
    void stop();
    void waitForPlayers();
    bool areAllPlayersReady() const;

private:
    struct PlayerSession {
        std::shared_ptr<sockpp::tcp_socket> socket;
        PlayerInfo info;
    };

    int port_;
    std::string serverAddress_;
    sockpp::tcp_acceptor acceptor_;
    bool running_ = true;
    int nextPlayerId_ = 0;
    std::unordered_map<int, PlayerSession> players_;
    mutable std::mutex playersMutex_;

    int handleNewConnection(sockpp::tcp_socket sock);
    void processPlayerActions(int playerIndex);
    void startGame();
    void broadcastPlayerList();
    bool setPlayerState(int playerId, PlayerState state);
    std::shared_ptr<sockpp::tcp_socket> getPlayerSocket(int playerIndex) const;
    void handleDisconnect(int playerIndex);
};

#endif // SERVER_HPP
