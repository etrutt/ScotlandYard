#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <sockpp/tcp_connector.h>
#include <functional>
#include <nlohmann/json.hpp>
#include <string>
#include <thread>
#include <vector>
#include <mutex>
#include <atomic> // <-- Required

// Make sure these paths are correct for your project
#include "shared/messages.hpp"
#include "shared/player_info.hpp"
#include "shared/player_types.hpp"

class Client {
public:
    Client(const std::string &serverAddress, int port, std::string playerName);
    ~Client();

    // --- Outgoing commands ---
    void sendAction(nlohmann::json &actionJson);
    void setUpdateCallback(std::function<void(const std::string &)> callback);
    void clearUpdateCallback(); // <-- Required for safe shutdown
    void sendName(const std::string &name);
    void toggleReady();
    void sendStartGame();
    // ... other send functions

    // --- Local state ---
    int getPlayerId() const;
    std::vector<PlayerInfo> getPlayerList() const;
    bool areAllPlayersReady() const;

private:
    sockpp::tcp_connector connection;
    std::thread listenerThread;
    int playerId = -1;

    // Thread-safe members
    std::atomic<bool> running{true};

    std::vector<PlayerInfo> playerList_;
    mutable std::mutex playerListMutex_;

    std::function<void(const std::string &)> updateCallback;
    std::string pendingMessage;
    std::mutex callbackMutex_;

    // Private methods
    void listenForServerMessages();
    void handleServerMessage(const nlohmann::json &message);
    void notifyUpdate(const std::string &message);
};

#endif // CLIENT_HPP


// #ifndef CLIENT_HPP
// #define CLIENT_HPP

// #include <sockpp/tcp_connector.h>

// #include <functional>
// #include <nlohmann/json.hpp>
// #include <string>
// #include <thread>
// #include <vector>
// #include <mutex>
// #include <atomic>

// #include "shared/messages.hpp"
// #include "shared/player_info.hpp"
// #include "shared/player_types.hpp"

// /**
//  * @class Client
//  * @brief Owns the TCP connection, translates UI intents into protocol messages, and dispatches server updates.
//  *
//  * Client spins up a reader thread as soon as it connects to the server. Messages coming from the wire are parsed,
//  * cached as lobby snapshots, and forwarded to the UI via an optional callback. Outgoing actions are assembled into
//  * JSON payloads and written through the single underlying socket.
//  */
// class Client {
// public:
//     /**
//      * @brief Establishes a connection and starts the background receive loop.
//      */
//     Client(const std::string &serverAddress, int port, std::string playerName);

//     /**
//      * @brief Joins the receive thread and closes the socket on destruction.
//      */
//     ~Client();

//     // --- Outgoing commands --------------------------------------------------

//     /**
//      * @brief Sends a raw JSON payload with no additional validation.
//      *
//      * Used internally by the typed helper methods; callers are expected to pass already-formed protocol messages.
//      */
//     void sendAction(nlohmann::json &actionJson);

//     /**
//      * @brief Registers a listener that receives every JSON payload emitted by the server.
//      *
//      * The callback is invoked from the listening thread. Keep handlers lightweight and defer long work to the UI
//      * thread.
//      */
//     void setUpdateCallback(std::function<void(const std::string &)> callback);



//     void clearUpdateCallback();



//     /**
//      * @brief Sends the local player's name to the server.
//      */
//     void sendName(const std::string &playerName);

//     /**
//      * @brief Informs the server about the preferred role.
//      */
//     void sendRolePreference(PlayerRole selectedRole);
//     /**
//      * @brief Toggles the ready state for this client.
//      */
//     void toggleReady();
//     /**
//      * @brief Requests the host to start the game.
//      */
//     void sendStartGame();
//     /**
//      * @brief Submits a move (ticket + destination) to the server.
//      */
//     void submitMove(TicketType ticket, int destination);

//     /**
//      * @brief Sends a chat message to the shared lobby channel.
//      */
//     void sendChat(const std::string &text);

//     // --- Local state --------------------------------------------------------

//     /**
//      * @brief Returns the server-assigned player id.
//      */
//     int getPlayerId() const;

//     /**
//      * @brief Returns the latest cached lobby snapshot for UI consumption.
//      */
//     std::vector<PlayerInfo> getPlayerList() const;

//     /**
//      * @brief Evaluates the cached lobby snapshot against the server readiness rules.
//      */
//     bool areAllPlayersReady() const;

// private:
//     sockpp::tcp_connector connection;
//     std::thread listenerThread;
//     int playerId = -1;
//     std::function<void(const std::string &)> updateCallback;
//     std::string pendingMessage;
//     //bool running = true;
//     std::atomic<bool> running{true};
//     std::vector<PlayerInfo> playerList_;
//     mutable std::mutex playerListMutex_;
//     std::mutex callbackMutex_;

//     /**
//      * @brief Background loop reading from the socket while connected.
//      *
//      * Blocks on the socket, parses complete messages, and hands them to handleServerMessage().
//      */
//     void listenForServerMessages();

//     /**
//      * @brief Deserializes a server message and applies the corresponding side effects.
//      *
//      * Updates cached lobby data and fires the update callback if one is registered.
//      */
//     void handleServerMessage(const nlohmann::json &message);

//     /**
//      * @brief Delivers the raw JSON payload to the callback, buffering if none is set yet.
//      */
//     void notifyUpdate(const std::string &message);
// };

// #endif // CLIENT_HPP
