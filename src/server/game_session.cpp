#include "server/game_session.hpp"

#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

GameSession::GameSession(std::vector<PlayerInfo> players) :
    players_(std::move(players)), chatService_(&players_), state_() {
    state_.started = false;
}

void GameSession::start() {
    // Derive the canonical player ordering and populate the shared game state snapshot.
    state_.round = 1;
    state_.currentPlayerId = -1;
    state_.players.clear();
    state_.players.reserve(players_.size());
    state_.map = MapGraph();
    state_.travelLog = TravelLog();
    state_.ticketInventories.clear();
    state_.isRevealRound = false;
    state_.gameOver = GameOver::None;

    // assign player role
    std::vector<int> preferMisterX;
    for (int i = 0; i < static_cast<int>(players_.size()); ++i) {
        auto &player = players_[i];
        if (player.role == PlayerRole::MisterX) {
            preferMisterX.push_back(i);
        }
        player.role = PlayerRole::Detective;
    }

    // assign mister x and put him in the front
    if (!players_.empty()) {
        int chosen = 0;
        if (preferMisterX.empty()) {
            chosen = rand() % players_.size();
        } else {
            chosen = preferMisterX[rand() % preferMisterX.size()];
        }

        players_[chosen].role = PlayerRole::MisterX;
        std::cout << players_[chosen].name << " is Mister X" << std::endl;
        if (chosen != 0) {
            std::swap(players_[0], players_[chosen]);
        }
    }

    // set up ticket manager
    ticketManager_ = TicketManager(players_);

    // setup turn manger
    turnManager_ = TurnManager(players_);
    state_.currentPlayerId = turnManager_.getCurrentPlayerId();

    // setup player states
    for (auto &player: players_) {
        player.position = state_.map.assign_starting_position(player.role);
        player.state = PlayerState::InGame;
    }
    state_.players = players_;
    for (const auto &player: players_) {
        state_.ticketInventories[player.id] = ticketManager_.getInventory(player.id);
    }
    state_.started = true;
}

const GameState &GameSession::state() const { return state_; }

void GameSession::applyMove(int playerId, TicketType ticket, int destination) {
    (void) playerId;
    (void) ticket;
    (void) destination;
}

void GameSession::updatePlayerTurn() {}

void GameSession::updatePlayerPosition(int playerId, int destination) {
    (void) playerId;
    (void) destination;
}

void GameSession::endTurn() {}

void GameSession::processChatMessage(int playerId, const std::string &message) {
    (void) playerId;
    (void) message;
}

const std::vector<ChatEntry> &GameSession::chatLog() const { return chatService_.messages(); }

void GameSession::checkWinCondition() {}

PlayerInfo *GameSession::findPlayer(int playerId) {
    (void) playerId;
    return nullptr;
}

void GameSession::syncSharedPlayers(bool forceReveal) { (void) forceReveal; }

void GameSession::recordTravel(int playerId, TicketType ticket, int destination, bool revealed) {
    (void) playerId;
    (void) ticket;
    (void) destination;
    (void) revealed;
}
