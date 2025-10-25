#ifndef LOBBYMANAGER_HPP
#define LOBBYMANAGER_HPP

#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <sockpp/tcp_socket.h>

#include "server/player_directory.hpp"
#include "shared/player_info.hpp"

/**
 * @class LobbyManager
 * @brief Skeleton for managing lobby state prior to a game session.
 */
class LobbyManager {
public:
    /**
     * @brief Connection tuple for a player tracked in the lobby.
     */
    struct PlayerConnection {
        int playerId;
        std::shared_ptr<sockpp::tcp_socket> socket;
    };

    explicit LobbyManager(PlayerDirectory &directory);

    /**
     * @brief Registers a new player and tracks their socket.
     */
    PlayerInfo registerPlayer(int playerId, const std::string &name, std::shared_ptr<sockpp::tcp_socket> socket);

    /**
     * @brief Returns the information of a tracked player.
     */
    std::optional<PlayerInfo> getPlayerInfo(int playerId) const;

    /**
     * @brief Unregisters the player and returns their session.
     */
    std::optional<PlayerConnection> removePlayer(int playerId);

    /**
     * @brief Updates the lobby/game state for a player if present.
     */
    bool setPlayerState(int playerId, PlayerState state);

    /**
     * @brief Stores the requested role for a player that is still in the lobby.
     */
    bool setPlayerRole(int playerId, PlayerRole role);

    /**
     * @brief Checks whether the lobby has a valid set of ready players.
     */
    bool areAllPlayersReady() const;

    /**
     * @brief Returns true if at least one player is in the lobby.
     */
    bool hasPlayers() const;

    /**
     * @brief Returns the socket handle for the given player.
     */
    std::shared_ptr<sockpp::tcp_socket> socketFor(int playerId) const;

    /**
     * @brief Returns a thread-safe copy of the tracked sessions.
     */
    std::vector<PlayerConnection> snapshotConnections() const;

    /**
     * @brief Returns the tracked player information for all players in the lobby.
     */
    std::vector<PlayerInfo> snapshotPlayerInfos() const;

    /**
     * @brief Assigns the same state to all known players.
     */
    void setAllPlayersState(PlayerState state);

    /**
     * @brief Releases all sockets and clears the lobby.
     */
    std::vector<PlayerConnection> releaseAllPlayers();

private:
    /**
     * @brief Checks for the presence of a player while holding the mutex.
     */
    bool containsPlayer(int playerId) const;

    PlayerDirectory &directory_;
    mutable std::mutex playersMutex_;
    std::unordered_map<int, PlayerConnection> players_;

    /**
     * @brief Registers a player socket with the lobby map.
     */
    void addPlayerConnection(int playerId, std::shared_ptr<sockpp::tcp_socket> socket);
};

#endif // LOBBYMANAGER_HPP
