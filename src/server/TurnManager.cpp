#include "server/TurnManager.hpp"

#include <algorithm>

TurnManager::TurnManager(const std::vector<PlayerInfo> &players) { buildTurnOrder(players); }

int TurnManager::getCurrentPlayerId() const {
    if (turnOrder_.empty()) {
        return -1;
    }
    return turnOrder_[currenPlayer];
}

void TurnManager::advanceTurn() {
    if (turnOrder_.empty()) {
        return;
    }
    currenPlayer = (currenPlayer + 1) % turnOrder_.size();
}

void TurnManager::buildTurnOrder(const std::vector<PlayerInfo> &players) {
    currenPlayer = 0;

    for (const auto &player: players) {
        turnOrder_.push_back(player.id);
    }
}
