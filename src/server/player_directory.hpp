#ifndef PLAYERDIRECTORY_HPP
#define PLAYERDIRECTORY_HPP

#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <sockpp/tcp_socket.h>

#include "shared/player_info.hpp"

/**
 * @class PlayerDirectory
 * @brief Thread-safe registry owning authoritative player records and sockets.
 *
 * Access is guarded by an internal mutex so it can be used from acceptor, lobby, and game threads alike. Other
 * components (Server, LobbyManager, GameSession) copy snapshots from here but never mutate PlayerInfo directly.
 */
class PlayerDirectory {
public:
    /**
     * @struct PlayerConnection
     * @brief Lightweight view exposing a player's socket.
     */
    struct PlayerConnection {
        int playerId;
        std::shared_ptr<sockpp::tcp_socket> socket;
    };

    /**
     * @struct PlayerRecord
     * @brief Internal storage combining player info and socket handle.
     */
    struct PlayerRecord {
        PlayerInfo info;
        std::shared_ptr<sockpp::tcp_socket> socket;
    };

    PlayerDirectory() = default;

    /**
     * @brief Returns the number of registered players.
     *
     * Uses a lock_guard to avoid data races with concurrent modifications.
     */
    int size() const;

    /**
     * @brief Registers a player with lobby defaults and stores their socket.
     *
     * Existing entries with the same id are overwritten to recover from reconnects.
     */
    PlayerInfo registerPlayer(int playerId, const std::string &name, std::shared_ptr<sockpp::tcp_socket> socket);

    /**
     * @brief Retrieves a snapshot of a stored player if present.
     *
     * Returns a copy so callers cannot mutate shared state inadvertently.
     */
    std::optional<PlayerInfo> getPlayer(int playerId) const;

    /**
     * @brief Returns the socket currently associated with the player.
     *
     * Returns nullptr if the entry is missing or if the player was released.
     */
    std::shared_ptr<sockpp::tcp_socket> socketFor(int playerId) const;

    /**
     * @brief Removes a player, returning their socket for clean shutdown.
     *
     * The socket is transferred to the caller so it can be closed without holding the mutex.
     */
    std::optional<PlayerConnection> removePlayer(int playerId);

    /**
     * @brief Updates the tracked state for a single player.
     *
     * Returns false if the player is missing.
     */
    bool updateState(int playerId, PlayerState state);

    /**
     * @brief Applies the supplied state to a group of players.
     *
     * Convenience wrapper used when transitioning from lobby to game.
     */
    void setAllPlayersState(const std::vector<int> &playerIds, PlayerState state);

    /**
     * @brief Updates the role preference for a player.
     *
     * Does nothing if the player is already gone or the role matches the existing value.
     */
    bool updateRole(int playerId, PlayerRole role);

    /**
     * @brief Returns snapshots for the requested player ids.
     *
     * Missing ids are skipped silently; the caller receives only the players that still exist.
     */
    std::vector<PlayerInfo> snapshot(const std::vector<int> &playerIds) const;

    /**
     * @brief Returns connection handles for all tracked players.
     *
     * The handles keep sockets alive even if the directory releases its copy.
     */
    std::vector<PlayerConnection> snapshotConnections() const;

    /**
     * @brief Releases every player, transferring socket ownership to caller.
     *
     * Used during shutdown to cleanly close all connections outside the mutex.
     */
    std::vector<PlayerConnection> releaseAllPlayers();

private:
    mutable std::mutex playersMutex_;
    std::unordered_map<int, PlayerRecord> players_;
};

#endif // PLAYERDIRECTORY_HPP
