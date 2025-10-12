#ifndef TURNMANAGER_HPP
#define TURNMANAGER_HPP

#include <vector>

#include "shared/player_info.hpp"

/**
 * @class TurnManager
 * @brief Placeholder for turn sequencing logic of a Scotland Yard match.
 */
class TurnManager {
public:
    TurnManager();

    int getCurrentPlayerId() const;
    void advanceTurn();
};

#endif // TURNMANAGER_HPP
