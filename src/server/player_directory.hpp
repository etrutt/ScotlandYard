#ifndef PLAYERDIRECTORY_HPP
#define PLAYERDIRECTORY_HPP

#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "shared/player_info.hpp"

/**
 * @class PlayerDirectory
 * @brief Thread-safe registry that owns the authoritative PlayerInfo records.
 */
class PlayerDirectory {
public:
    PlayerDirectory() = default;

    /**
     * @brief Returns the number of registered players.
     */
    int size() const;

    /**
     * @brief Creates or overwrites a player entry with lobby defaults.
     */
    PlayerInfo createPlayer(int playerId, const std::string &name);

    /**
     * @brief Removes a player entry if it exists.
     */
    void removePlayer(int playerId);

    /**
     * @brief Retrieves a copy of the stored player info.
     */
    std::optional<PlayerInfo> getPlayer(int playerId) const;

    /**
     * @brief Updates the lobby/game state for a player.
     */
    bool updateState(int playerId, PlayerState state);

    /**
     * @brief Updates the declared role for a player.
     */
    bool updateRole(int playerId, PlayerRole role);

    /**
     * @brief Sets the same state for a collection of players.
     */
    void setPlayersState(const std::vector<int> &playerIds, PlayerState state);

    /**
     * @brief Returns a snapshot of the requested players.
     */
    std::vector<PlayerInfo> snapshot(const std::vector<int> &playerIds) const;

private:
    /**
     * @brief Locates a player under lock, returning nullopt if missing.
     */
    std::optional<PlayerInfo> findPlayer(int playerId) const;

    mutable std::mutex playersMutex_;
    std::unordered_map<int, PlayerInfo> players_;
};

#endif // PLAYERDIRECTORY_HPP
