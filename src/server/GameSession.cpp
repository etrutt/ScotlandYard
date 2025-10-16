#include "server/GameSession.hpp"

#include <cstdlib>
#include <iostream>
#include <map>
#include <utility>

GameSession::GameSession(std::vector<std::shared_ptr<PlayerInfo>> players) :
    players_(std::move(players)), state_() {}

void GameSession::start() {
    state_.round = 1;
    state_.players.clear();
    state_.players.reserve(players_.size());
    state_.map = std::make_unique<MapGraph>();

    // assign player role
    std::vector<int> preferMisterX;
    for (int i = 0; i < static_cast<int>(players_.size()); ++i) {
        auto &playerPtr = players_[i];
        if (!playerPtr) {
            continue;
        }
        if (playerPtr->role == PlayerRole::MisterX) {
            preferMisterX.push_back(i);
        }
        playerPtr->role = PlayerRole::Detective;
    }

    // assign mister x and put him in the front
    if (!players_.empty()) {
        int chosen = 0;
        if (preferMisterX.empty()) {
            chosen = rand() % players_.size();
        } else {
            chosen = preferMisterX[rand() % preferMisterX.size()];
        }

        if (players_[chosen]) {
            players_[chosen]->role = PlayerRole::MisterX;
            std::cout << players_[chosen]->name << " is Mister X" << std::endl;
        }
        if (chosen != 0) {
            std::swap(players_[0], players_[chosen]);
        }
    }

    // setup player position
    for (auto &playerPtr: players_) {
        if (!playerPtr) {
            continue;
        }
        playerPtr->position = state_.map->assign_starting_position(playerPtr->role);
        playerPtr->state = PlayerState::InGame;
        state_.players.push_back(*playerPtr);
    }
    state_.started = true;

    // set up ticket manager
    ticketManager_ = TicketManager(state_.players);

    // setup turn manger
    turnManager_ = TurnManager(state_.players);
}
