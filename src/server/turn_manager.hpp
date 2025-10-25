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
     * @brief Define at which rounds Mister X should surface.
     */
    void setRevealRounds(const std::vector<int> &rounds);

    /**
     * @brief Checks whether Mister X should be revealed in the supplied round.
     */
    bool shouldRevealRound(int round) const;

    /**
     * @brief Convenience helper for the active round.
     */
    bool shouldRevealCurrentRound() const;

private:
    /**
     * @brief Builds the cyclic turn order from the provided players.
     */
    void buildTurnOrder(const std::vector<PlayerInfo> &players);

    std::vector<int> turnOrder_;
    std::size_t currentPlayerIndex_{0};
    int completedRounds_{0};
    std::unordered_set<int> revealRounds_;
};

#endif // TURNMANAGER_HPP
