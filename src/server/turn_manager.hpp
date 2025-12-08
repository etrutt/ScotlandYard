#ifndef TURNMANAGER_HPP
#define TURNMANAGER_HPP

#include <cstddef>
#include <unordered_set>
#include <vector>

#include "shared/player_info.hpp"

/**
 * @class TurnManager
 * @brief Manages the turn order for all players in a session.
 */
class TurnManager {
public:
    TurnManager() = default;
    explicit TurnManager(const std::vector<PlayerInfo> &players);

    /**
     * @brief Returns the player id whose turn is active.
     */
    int getCurrentPlayerId() const;

    /**
     * @brief Moves the turn pointer to the next player in the cycle.
     */
    void advanceTurn();

    /**
     * @brief Rebuild the turn cycle from a new set of players.
     */
    void reset(const std::vector<PlayerInfo> &players);

    /**
     * @brief Returns the currently active round (1-based).
     */
    int currentRound() const;

    /**
     * @brief Checks whether Mister X should be revealed in the supplied round.
     */
    bool shouldRevealRound(int round) const;

    /**
     * @brief Handles Double move and increases turn counter
     */
    void handleDoubleMove();

    /**
     * @brief Returns whether it is a double move.
     */
    bool isDoubleMove() const;

    /**
     * @brief Returns whether the previous move was a double move.
     */
    bool wasDoubleMove() const;

    /**
     * @brief Removes a player id from the current turn order.
     */
    void removePlayer(int playerId);

private:
    /**
     * @brief Builds the cyclic turn order from the provided players.
     */
    void buildTurnOrder(const std::vector<PlayerInfo> &players);

    std::vector<int> turnOrder_;
    std::size_t turn_index_ = 0;
    int current_round{0};
    std::unordered_set<int> revealRounds_{3, 8, 13, 18, 24};
    bool double_move_active_ = false;
    bool double_move_was_active_ = false;
};

#endif // TURNMANAGER_HPP
