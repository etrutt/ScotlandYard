#ifndef TURNMANAGER_HPP
#define TURNMANAGER_HPP

#include <cstddef>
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

    int getCurrentPlayerId() const;
    void advanceTurn();

private:
    void buildTurnOrder(const std::vector<PlayerInfo> &players);

    std::vector<int> turnOrder_;
    std::size_t currenPlayer{0};
};

#endif // TURNMANAGER_HPP
