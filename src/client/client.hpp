#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <sockpp/tcp_connector.h>

#include <functional>
#include <nlohmann/json.hpp>
#include <string>
#include <thread>
#include <vector>

/**
 * @struct PlayerStatus
 * @brief Represents a lobby entry for a connected player.
 */
struct PlayerStatus {
    std::string name;
    bool isReady = false;
};

/**
 * @class Client
 * @brief Handles client-side networking and message dispatch.
 */
class Client {
public:
    Client(const std::string &serverAddress, int port, std::string playerName);
    ~Client();

    void sendAction(nlohmann::json &actionJson);
    void setUpdateCallback(std::function<void(const std::string &)> callback);

    int getPlayerIndex() const;

    void sendName(const std::string &playerName);
    void sendReady();
    void sendStartGame();

    std::vector<PlayerStatus> getPlayerList() const;
    bool areAllPlayersReady() const;

private:
    sockpp::tcp_connector connection;
    std::thread listenerThread;
    int playerIndex = -1;
    std::function<void(const std::string &)> updateCallback;
    std::string pendingMessage;
    bool running = true;
    std::vector<PlayerStatus> playerList_;

    void ServerListener();
    void handleServerMessage(const nlohmann::json &message);
    void notifyUpdate(const std::string &message);
};

#endif // CLIENT_HPP
