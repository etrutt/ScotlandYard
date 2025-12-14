#ifndef SERVER_HPP
#define SERVER_HPP

#include <sockpp/tcp_acceptor.h>
#include <sockpp/tcp_socket.h>

#include <memory>
#include <string>
#include <vector>

#include "server/lobby_manager.hpp"
#include "server/player_directory.hpp"
#include "shared/chat_entry.hpp"
#include "shared/messages.hpp"

class GameSession;

/**
 * @class Server
 * @brief Accepts TCP clients, orchestrates the lobby lifecycle, and launches game sessions.
 *
 * Server owns the acceptor socket and coordinates three layers of state:
 * PlayerDirectory holds authoritative player records, LobbyManager implements lobby-specific policies on top of it,
 * and GameSession runs the active round. GameSession is optional—constructed on demand and torn down once the round
 * finishes.
 */
class Server {
public:
    /**
     * @brief Binds the acceptor socket and sets up helpers for player management.
     */
    Server(std::string serverAddress, int port);

    /**
     * @brief Releases outstanding resources and joins worker threads.
     */
    ~Server();

    // --- Lifecycle ----------------------------------------------------------

    /**
     * @brief Starts the accept loop and begins handling clients.
     */
    void start();

    /**
     * @brief Stops the acceptor and releases all outstanding connections.
     */
    void stop();

    /**
     * @brief Blocking loop that continues to accept new players.
     */
    void waitForPlayers();

    // --- Helpers ------------------------------------------------------------

private:
    /**
     * @brief Performs the initial handshake with a newly connected socket.
     *
     * Validates the join request, registers the player in the directory, and queues lobby broadcasts.
     */
    int handleNewConnection(sockpp::tcp_socket sock);

    /**
     * @brief Reads and processes messages from a single player.
     *
     * Runs on a dedicated thread per player and terminates when the connection drops.
     */
    void processPlayerActions(int playerId);

    /**
     * @brief Moves ready players into an active game session.
     *
     * Builds the GameSession instance from the current lobby snapshot and updates all player states.
     */
    void startGame();

    /**
     * @brief Broadcasts the current lobby roster to all clients.
     */
    void broadcastPlayerList();

    /**
     * @brief Broadcasts the authoritative game snapshot to all clients.
     *
     * Typically fired after state transitions such as moves or reveal rounds.
     */
    void broadcastGameState();

    /**
     * @brief Relays a chat entry to every connected player.
     */
    void broadcastChat(const ChatEntry &entry);

    /**
     * @brief Relays a help message from the server to every connected player.
     */
    void broadcastHelp(const std::string &text);

    /**
     * @brief Relays an Error Message to a specific player.
     */
    void sendErrorMsg(int playerId, const std::string &text);

    /**
     * @brief Cleans up local state after a disconnect or read failure.
     *
     * Removes the player from the directory, broadcasts the new roster, and frees sockets.
     */
    void handleDisconnect(int playerId);

    /**
     * @brief Collects sockets for broadcasting without exposing lobby internals.
     */
    std::vector<std::shared_ptr<sockpp::tcp_socket>> snapshotSockets() const;
    /**
     * @brief Returns sockets for players currently participating in the active game.
     */
    std::vector<std::shared_ptr<sockpp::tcp_socket>> gameClientSockets() const;

    void endGameIfOver();

    /**
     * @brief updates the game edition for all clients.
     */
    void updateEdition(GameEdition newGameEdition);


    GameEdition serverGameEdition_ = GameEdition::SWISS;
    int port_;
    std::string serverAddress_;
    sockpp::tcp_acceptor acceptor_;
    bool running_ = true;
    int nextPlayerId_ = 0;

    PlayerDirectory playerDirectory_; ///< Owns player records and sockets for the entire process.
    LobbyManager lobbyManager_; ///< Lightweight façade that just holds a ref to playerDirectory_.
    std::unique_ptr<GameSession>
            activeGame_; ///< Optional session: constructed on demand, destroyed when the round ends.
};

#endif // SERVER_HPP
