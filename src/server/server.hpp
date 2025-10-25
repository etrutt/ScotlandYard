#ifndef SERVER_HPP
#define SERVER_HPP

#include <sockpp/tcp_acceptor.h>
#include <sockpp/tcp_socket.h>

#include <memory>
#include <string>

#include "server/lobby_manager.hpp"
#include "server/player_directory.hpp"
#include "shared/chat_entry.hpp"
#include "shared/messages.hpp"

class GameSession;

/**
 * @class Server
 * @brief Accepts TCP clients, manages lobby state, and bootstraps games.
 */
class Server {
public:
    Server(std::string serverAddress, int port);
    ~Server();

    /**
     * @brief Starts accepting player connections.
     */
    void start();

    /**
     * @brief Stops the server and releases all resources.
     */
    void stop();

    /**
     * @brief Blocking loop that continues to accept new players.
     */
    void waitForPlayers();

private:
    /**
     * @brief Creates lobby records for a freshly connected player.
     */
    int handleNewConnection(sockpp::tcp_socket sock);

    /**
     * @brief Message pump that processes actions from a single player.
     */
    void processPlayerActions(int playerId);

    /**
     * @brief Transitions all players into the game session.
     */
    void startGame();

    /**
     * @brief Broadcasts the current lobby snapshot to all players.
     */
    void broadcastPlayerList();

    /**
     * @brief Broadcasts the current game state to all players.
     */
    void broadcastGameState();

    /**
     * @brief Relays the supplied chat entry to every connected client.
     */
    void broadcastChat(const ChatEntry &entry);

    /**
     * @brief Removes a player that disconnected or errored.
     */
    void handleDisconnect(int playerId);

    int port_;
    std::string serverAddress_;
    sockpp::tcp_acceptor acceptor_;
    bool running_ = true;
    int nextPlayerId_ = 0;

    PlayerDirectory playerDirectory_;
    LobbyManager lobbyManager_;
    std::unique_ptr<GameSession> activeGame_;
};

#endif // SERVER_HPP
