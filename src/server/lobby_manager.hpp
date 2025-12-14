#ifndef LOBBYMANAGER_HPP
#define LOBBYMANAGER_HPP

#include <memory>
#include <optional>
#include <vector>

#include "server/player_directory.hpp"
#include "shared/player_info.hpp"

/**
 * @class LobbyManager
 * @brief Policy layer that implements lobby rules on top of PlayerDirectory.
 *
 * LobbyManager never owns player state; it delegates all mutations to the shared PlayerDirectory and works with copies
 * returned from snapshot calls. Its job is to provide lobby-specific policies (ready checks, role changes, state
 * transitions) without duplicating the underlying data.
 */
class LobbyManager {
public:
    using PlayerConnection = PlayerDirectory::PlayerConnection;

    /**
     * @brief Keeps a reference to the authoritative directory—no data copies are made.
     */
    explicit LobbyManager(PlayerDirectory &directory);

    /**
     * @brief Registers a player and links the socket to the directory.
     *
     * Assigns lobby defaults (PlayerState::Lobby, no role) and returns a fresh snapshot for broadcasting.
     */
    PlayerInfo registerPlayer(int playerId, const std::string &name, std::shared_ptr<sockpp::tcp_socket> socket);

    /**
     * @brief Returns lobby information for a single player.
     *
     * Provides a snapshot copy; modifications must go through the manager again.
     */
    std::optional<PlayerInfo> getPlayerInfo(int playerId) const;

    /**
     * @brief Removes a player and returns the released connection handle.
     *
     * Allows the caller (usually Server) to close the socket outside the mutex scope.
     */
    std::optional<PlayerConnection> removePlayer(int playerId);

    /**
     * @brief Updates the player's lobby state (ready/in lobby/in game).
     *
     * Returns false if the player is unknown or already in a terminal state.
     */
    bool setPlayerState(int playerId, PlayerState state);

    /**
     * @brief Stores the requested role for a player still in the lobby.
     *
     * Rejects updates once the player is marked Out of lobby or disconnected.
     */
    bool setPlayerRole(int playerId, PlayerRole role);

    /**
     * @brief Checks whether the lobby can transition into a game.
     *
     * Requires at least one player and all registered users being marked ready.
     */
    bool areAllPlayersReady() const;

    /**
     * @brief Returns true if any players are currently registered.
     */
    bool hasPlayers() const;

    /**
     * @brief Fetches the current socket for the specified player.
     *
     * Returns nullptr if the player has already been removed or never registered.
     */
    std::shared_ptr<sockpp::tcp_socket> socketFor(int playerId) const;

    /**
     * @brief Returns copies of the currently tracked connections.
     *
     * Safe to use outside the class for broadcasting without holding the directory mutex.
     */
    std::vector<PlayerConnection> snapshotConnections() const;

    /**
     * @brief Returns player info snapshots for every tracked player.
     *
     * Used to refresh the lobby UI or seed a GameSession.
     */
    std::vector<PlayerInfo> snapshotPlayerInfos() const;

    /**
     * @brief Returns sockets for players currently in the requested state.
     *
     * Keeps sockets aligned with their player infos by deriving both from the same snapshot ordering.
     */
    std::vector<std::shared_ptr<sockpp::tcp_socket>> socketsForState(PlayerState state) const;

    /**
     * @brief Sets the same state for every tracked player.
     */
    void setAllPlayersState(PlayerState state);

    /**
     * @brief Releases every connection and clears the underlying directory.
     *
     * Returns sockets so the caller can close them without blocking other operations.
     */
    std::vector<PlayerConnection> releaseAllPlayers();

private:
    PlayerDirectory &directory_;
    /**
     * @brief Helper to extract player ids from connection snapshots.
     *
     * Keeps setAllPlayersState() free from duplicate iteration logic.
     */
    static std::vector<int> connectionIds(const std::vector<PlayerConnection> &connections);
};

#endif // LOBBYMANAGER_HPP
