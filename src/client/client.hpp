#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <sockpp/tcp_connector.h>

#include <functional>
#include <nlohmann/json.hpp>
#include <string>
#include <thread>
#include <vector>

#include "shared/messages.hpp"
#include "shared/player_info.hpp"
#include "shared/player_types.hpp"

/**
 * @class Client
 * @brief Handles client-side networking and message dispatch.
 */
class Client {
public:
    Client(const std::string &serverAddress, int port, std::string playerName);
    ~Client();

    /**
     * @brief Sends an arbitrary message to the server.
     */
    void sendAction(nlohmann::json &actionJson);
    /**
     * @brief Registers a callback that receives raw JSON payloads from the server.
     */
    void setUpdateCallback(std::function<void(const std::string &)> callback);

    /**
     * @brief Returns the server-assigned player id.
     */
    int getPlayerId() const;

    /**
     * @brief Sends the local player's name to the server.
     */
    void sendName(const std::string &playerName);
    /**
     * @brief Informs the server about the preferred role.
     */
    void sendRolePreference(PlayerRole selectedRole);
    /**
     * @brief Toggles the ready state for this client.
     */
    void toggleReady();
    /**
     * @brief Requests the host to start the game.
     */
    void sendStartGame();
    /**
     * @brief Sends a chat message to the server.
     */
    void sendChat(const std::string &text);
    /**
     * @brief Submits a move (ticket + destination) to the server.
     */
    void submitMove(TicketType ticket, int destination);

    /**
     * @brief Returns the latest cached lobby snapshot.
     */
    std::vector<PlayerInfo> getPlayerList() const;
    /**
     * @brief Checks whether the lobby snapshot matches the ready constraints.
     */
    bool areAllPlayersReady() const;

private:
    sockpp::tcp_connector connection;
    std::thread listenerThread;
    int playerId = -1;
    std::function<void(const std::string &)> updateCallback;
    std::string pendingMessage;
    bool running = true;
    std::vector<PlayerInfo> playerList_;

    /**
     * @brief Background loop reading from the socket while connected.
     */
    void listenForServerMessages();
    /**
     * @brief Deserializes a server message and updates local state.
     */
    void handleServerMessage(const nlohmann::json &message);
    /**
     * @brief Notifies listeners or caches the message until a listener arrives.
     */
    void notifyUpdate(const std::string &message);
};

#endif // CLIENT_HPP
