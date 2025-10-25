#include "server/turn_manager.hpp"

#include <algorithm>

TurnManager::TurnManager(const std::vector<PlayerInfo> &players) { reset(players); }

int TurnManager::getCurrentPlayerId() const {
    if (turnOrder_.empty()) {
        return -1;
    }
    return turnOrder_[currentPlayerIndex_];
}

void TurnManager::advanceTurn() {}

void TurnManager::reset(const std::vector<PlayerInfo> &players) { (void) players; }

int TurnManager::currentRound() const { return 0; }

void TurnManager::setRevealRounds(const std::vector<int> &rounds) { (void) rounds; }

bool TurnManager::shouldRevealRound(int round) const {
    (void) round;
    return false;
}

bool TurnManager::shouldRevealCurrentRound() const { return false; }

void TurnManager::buildTurnOrder(const std::vector<PlayerInfo> &players) { (void) players; }
