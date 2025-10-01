#ifndef SERVER_HPP
#define SERVER_HPP

#include <sockpp/tcp_acceptor.h>
#include <sockpp/tcp_socket.h>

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

    void markPlayerReady(int playerId);
    bool areAllPlayersReady() const;

private:
    std::unordered_map<int, bool> playerReadyStatus_;
    int port_;
    std::string serverAddress_;
    sockpp::tcp_acceptor acceptor_;
    std::unordered_map<int, std::unique_ptr<sockpp::tcp_socket>> clients_;
    bool running_ = true;
    std::vector<std::string> playerNames_;

    int handleNewConnection(sockpp::tcp_socket sock, int &playerCounter);
    void processPlayerActions(int playerIndex);
    void handlePostConnection(int playerIndex);
    void startGame();
};

#endif // SERVER_HPP
