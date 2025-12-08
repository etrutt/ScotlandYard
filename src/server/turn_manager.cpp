#include "server/turn_manager.hpp"

#include <algorithm>

TurnManager::TurnManager(const std::vector<PlayerInfo> &players) { reset(players); }

int TurnManager::getCurrentPlayerId() const {
    if (turnOrder_.empty()) {
        return -1;
    }
    return turnOrder_[turn_index_];
}

void TurnManager::advanceTurn() {
    if (turnOrder_.empty()) {
        return;
    }

    if (isDoubleMove()) {
        ++current_round;
        double_move_active_ = false;
        double_move_was_active_ = true;
        return;
    }

    turn_index_ = (turn_index_ + 1) % turnOrder_.size();
    if (turn_index_ == 0) {
        ++current_round;
    }
    double_move_was_active_ = false;
}

void TurnManager::reset(const std::vector<PlayerInfo> &players) {
    buildTurnOrder(players);
    turn_index_ = 0;
    current_round = turnOrder_.empty() ? 0 : 1;
}

int TurnManager::currentRound() const { return current_round; }

bool TurnManager::shouldRevealRound(int round) const {
    if (round <= 0) {
        return false;
    }
    return revealRounds_.count(round) > 0;
}

void TurnManager::handleDoubleMove() {
    double_move_active_ = true;
    double_move_was_active_ = false;
}

bool TurnManager::isDoubleMove() const { return double_move_active_; }

bool TurnManager::wasDoubleMove() const { return double_move_was_active_; }

void TurnManager::removePlayer(int playerId) {
    auto it = std::find(turnOrder_.begin(), turnOrder_.end(), playerId);
    if (it == turnOrder_.end()) {
        return;
    }

    std::size_t idx = static_cast<std::size_t>(std::distance(turnOrder_.begin(), it));
    turnOrder_.erase(it);

    if (turnOrder_.empty()) {
        turn_index_ = 0;
        return;
    }

    if (idx < turn_index_ || turn_index_ >= turnOrder_.size()) {
        if (turn_index_ > 0) {
            --turn_index_;
        } else {
            turn_index_ = 0;
        }
    }

    turn_index_ %= turnOrder_.size();
}

void TurnManager::buildTurnOrder(const std::vector<PlayerInfo> &players) {
    turnOrder_.clear();
    turnOrder_.reserve(players.size());

    for (const auto &player: players) {
        if (player.state != PlayerState::Disconnected) {
            turnOrder_.push_back(player.id);
        }
    }
}
