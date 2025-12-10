#include "server/game_session.hpp"

#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

GameSession::GameSession(std::vector<PlayerInfo> players) :
    players_(std::move(players)), chatService_(&players_), state_() {
    state_.started = false;
    state_.gameOverReason.clear();
}


void GameSession::start(GameEdition finalEdition) {
    // Derive the canonical player ordering and populate the shared game state snapshot.
    state_.round = 1;
    state_.currentPlayerId = -1;
    state_.players.clear();
    state_.players.reserve(players_.size());
    // state_.map = MapGraph(); // loads map from file
    state_.map.set_GameEdition(finalEdition);
    state_.travelLog = TravelLog();
    state_.ticketInventories.clear();
    state_.isRevealRound = false;
    state_.gameOver = GameOver::None;
    state_.gameOverReason.clear();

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
    int detective_idx = 0;
    for (auto &player: players_) {
        player.position = state_.map.assign_starting_position(player.role, detective_idx);
        player.state = PlayerState::InGame;
    }
    state_.players = players_;
    for (const auto &player: players_) {
        state_.ticketInventories[player.id] = ticketManager_.getInventory(player.id);
    }

    // set general state informations
    state_.round = turnManager_.currentRound();
    state_.currentPlayerId = turnManager_.getCurrentPlayerId();
    state_.isRevealRound = turnManager_.shouldRevealRound(state_.round);
}

const GameState &GameSession::state() const { return state_; }

bool GameSession::applyMove(int playerId, TicketType ticket, int destination, std::string *errorReason) {
    if (state_.currentPlayerId != playerId) {
        if (errorReason) {
            *errorReason = "It is not your turn!";
        }
        std::cerr << "Not player " << playerId << "'s turn." << std::endl;
        return false;
    }

    // loop through since its reordered by the turn order
    auto playerIt = findPlayer(playerId);

    if (playerIt == nullptr) {
        std::cerr << "Unknown player " << playerId << " attempted to move." << std::endl;
        return false;
    }

    const int currentLocation = playerIt->position;
    const auto connections = state_.map.getConnections(currentLocation);
    auto connectionIt = std::find_if(connections.begin(), connections.end(), [&](const MapGraph::Connection &conn) {
        if (conn.destination != destination) {
            return false;
        }
        if (ticket == TicketType::Generalabonnement) {
            return true; // GA acts as wildcard for any connection.
        }
        return conn.via == ticket;
    });

    if (connectionIt == connections.end()) {
        if (errorReason) {
            *errorReason = "Illegal move: You have no connection from " + std::to_string(currentLocation) + " to " +
                           std::to_string(destination) + ".";
        }
        std::cerr << "Illegal move: player " << playerId << " has no connection from " << currentLocation << " to "
                  << destination << std::endl;
        return false;
    }
    // Subtract used ticket
    if (!ticketManager_.useTicket(playerId, ticket, 1)) {
        if (errorReason) {
            *errorReason = "Illegal move: You have no tickets of type " + ticketTypeToString(ticket) + " to get from " +
                           std::to_string(currentLocation) + " to " + std::to_string(destination) + ".";
        }
        std::cerr << "Illegal move: player " << playerId << " has no tickets of type " << ticket << " to get from "
                  << currentLocation << " to " << destination << std::endl;
        return false;
    }
    state_.ticketInventories.at(playerId) = ticketManager_.getInventory(playerId);
    // Add ticket to Mr.X counter / Check if not another detective is already occupying field.
    if (playerIt->role != PlayerRole::MisterX) {
        auto sameField = std::find_if(state_.players.begin(), state_.players.end(), [&](const PlayerInfo &p) {
            return p.role != PlayerRole::MisterX && p.position == destination;
        });
        if (sameField != state_.players.end()) {
            if (errorReason) {
                *errorReason = "The Destination field is already occupied by another detective : Player " +
                               std::to_string(sameField->id);
            }
            std::cerr << "The Destination field is already occuped by another detective : Player " << sameField->id
                      << std::endl;
            ticketManager_.grantTicket(playerId, ticket, 1);
            return false;
        }

        auto mrXIt = std::find_if(state_.players.begin(), state_.players.end(),
                                  [](const PlayerInfo &p) { return p.role == PlayerRole::MisterX; });
        if (mrXIt == state_.players.end()) {
            std::cerr << "No Mr.X has been found in the players" << std::endl;
            return false;
        }
        ticketManager_.grantTicket(mrXIt->id, ticket, 1);
        state_.ticketInventories.at(mrXIt->id) = ticketManager_.getInventory(mrXIt->id);
    }
    // Record Travel Log
    if (playerIt->role == PlayerRole::MisterX) {
        recordTravel(playerId, ticket, destination, state_.isRevealRound);
    }
    // TODO: work in progress
    updatePlayerPosition(playerId, destination);

    endTurn(errorReason);
    return true;
}

bool GameSession::doubleMove(int playerId, std::string *errorReason) {
    if (state_.currentPlayerId != playerId) {
        if (errorReason) {
            *errorReason = "It is not your turn!";
        }
        std::cerr << "Not player " << playerId << "'s turn." << std::endl;
        return false;
    }

    if (turnManager_.isDoubleMove()) {
        if (errorReason) {
            *errorReason = "Double Move is already active!";
        }
        std::cerr << "Double Move is already active" << std::endl;
        return false;
    }
    auto playerIt = findPlayer(playerId);

    if (playerIt == nullptr) {
        std::cerr << "Unknown player " << playerId << " attempted a double move." << std::endl;
        return false;
    }

    if (playerIt->role != PlayerRole::MisterX) {
        if (errorReason) {
            *errorReason = "You cannot double move, you are a detective!";
        }
        std::cerr << "Detective attempted double move" << std::endl;
        return false;
    }

    if (!ticketManager_.useTicket(playerId, TicketType::Halbtax)) {
        if (errorReason) {
            *errorReason = "You have no double moves left!";
        }
        std::cerr << "Mr. X has no double moves left" << std::endl;
        return false;
    }

    if (turnManager_.wasDoubleMove()) {
        if (errorReason) {
            *errorReason = "You cannot chain a double move into a double move!";
        }
        std::cerr << "Mr. X can not use a double move in a double move " << std::endl;
        return false;
    }

    state_.ticketInventories.at(playerId) = ticketManager_.getInventory(playerId);
    turnManager_.handleDoubleMove();

    return true;
}
// Becomes obsolete as player turn update is handled in endTurn(). Kept around
// As it might become handy for double move implementation
void GameSession::updatePlayerTurn() {}

void GameSession::updatePlayerPosition(int playerId, int destination) {
    auto playerIt = findPlayer(playerId);
    if (playerIt) {
        playerIt->position = destination;
    }
}

void GameSession::endTurn(std::string *helpMessage) {
    int playerId = turnManager_.getCurrentPlayerId();
    auto playerIt = findPlayer(playerId);
    int currentRound = turnManager_.currentRound();
    // Handle reveal rounds, only hide Mr.X after a round of him being shown
    if (turnManager_.shouldRevealRound(currentRound) && playerIt->role == PlayerRole::MisterX) {
        state_.isRevealRound = true;
        if (helpMessage) {
            *helpMessage = "Mr. X is revealed for the duration of this round";
        }
    } else if (playerIt->role == PlayerRole::MisterX) {
        state_.isRevealRound = false;
    }
    turnManager_.advanceTurn();

    playerId = turnManager_.getCurrentPlayerId();
    currentRound = turnManager_.currentRound();

    state_.round = currentRound;
    state_.currentPlayerId = playerId;
    skipStuckDetectives();
    checkWinCondition();
}

void GameSession::processChatMessage(int playerId, const std::string &message) {
    chatService_.processMessage(playerId, message);
}

const std::vector<ChatEntry> &GameSession::chatLog() const { return chatService_.messages(); }

void GameSession::checkWinCondition() {
    // Get Mr.X's position
    auto mrXIt = std::find_if(state_.players.begin(), state_.players.end(),
                              [](const PlayerInfo &p) { return p.role == PlayerRole::MisterX; });
    int location = mrXIt->position;
    int mrXId = mrXIt->id;
    // Was Mr. X captured?
    for (auto p: state_.players) {
        if (p.position == location && p.role != PlayerRole::MisterX) {
            setGameOver(GameOver::Detectives, "Mister X was caught");
            std::cout << "Mr X was captured at node " << p.position << std::endl;
            return;
        }
    }
    // Did Mr.X sucessfully evade the detectives
    if (state_.round > 24) {
        setGameOver(GameOver::MisterX, "Mr X survived all rounds");
        std::cout << "Mr X evaded all of the detectives " << std::endl;
        return;
    }
    // Only checked after the last detective moved e.g. it is newly Mr.X's turn
    if (turnManager_.getCurrentPlayerId() == mrXId) {
        // Can Mr.X move in the next turn, without going on a detectives field?
        const auto possibleConnections = state_.map.getConnections(location);
        bool movePossible = false;
        for (auto conn: possibleConnections) {
            int destination = conn.destination;
            TicketType ticket = conn.via;

            bool occupied = false;
            for (auto p: state_.players) {
                if (p.position == destination) {
                    occupied = true;
                    break;
                }
            }

            bool ticketAvail = ticketManager_.ticketAvailable(mrXId, ticket);

            if (!occupied && ticketAvail) {
                movePossible = true;
                break;
            }
        }
        if (!movePossible) {
            setGameOver(GameOver::Detectives, "Mister X cannot move anymore");
            std::cout << "Mr X was cornered by the detectives" << std::endl;
            return;
        }
    }
}

PlayerInfo *GameSession::findPlayer(int playerId) {
    auto playerIt = std::find_if(state_.players.begin(), state_.players.end(),
                                 [playerId](const PlayerInfo &p) { return p.id == playerId; });
    if (playerIt == state_.players.end()) {
        return nullptr;
    }
    return &(*playerIt);
}

void GameSession::syncSharedPlayers(bool forceReveal) { (void) forceReveal; }


void GameSession::recordTravel(int playerId, TicketType ticket, int destination, bool revealed) {
    state_.travelLog.recordMove(turnManager_.currentRound(), playerId, destination, ticket, revealed);
}

bool GameSession::detectiveHasMoves(const PlayerInfo &player) const {
    const auto connections = state_.map.getConnections(player.position);
    for (const auto &conn: connections) {
        if (ticketManager_.ticketAvailable(player.id, conn.via) ||
            ticketManager_.ticketAvailable(player.id, TicketType::Generalabonnement)) {
            return true;
        }
    }
    return false;
}

bool GameSession::anyDetectiveCanMove() const {
    for (const auto &p: state_.players) {
        if (p.role == PlayerRole::Detective && detectiveHasMoves(p)) {
            return true;
        }
    }
    return false;
}

void GameSession::skipStuckDetectives() {
    while (true) {
        int currentId = turnManager_.getCurrentPlayerId();
        if (currentId == -1) {
            state_.currentPlayerId = -1;
            setGameOver(GameOver::MisterX, "No players left in game");
            return;
        }

        auto *player = findPlayer(currentId);
        if (!player) {
            return;
        }

        if (player->role == PlayerRole::MisterX && !anyDetectiveCanMove()) {
            setGameOver(GameOver::MisterX, "No detectives can move anymore");
            state_.currentPlayerId = -1;
            return;
        }

        if (player->role == PlayerRole::MisterX || detectiveHasMoves(*player)) {
            state_.currentPlayerId = currentId;
            state_.round = turnManager_.currentRound();
            return;
        }

        std::cout << "Skipping detective " << player->id << " (no tickets left)" << std::endl;
        turnManager_.removePlayer(currentId);

        bool detectivesRemain = std::any_of(state_.players.begin(), state_.players.end(),
                                            [](const PlayerInfo &p) { return p.role == PlayerRole::Detective; });
        if (!detectivesRemain) {
            setGameOver(GameOver::MisterX, "Detectives all left");
            state_.currentPlayerId = -1;
            return;
        }
    }
}

bool GameSession::removePlayer(int playerId) {
    auto itState = std::find_if(state_.players.begin(), state_.players.end(),
                                [playerId](const PlayerInfo &p) { return p.id == playerId; });
    if (itState == state_.players.end()) {
        return false;
    }

    bool removedMrX = itState->role == PlayerRole::MisterX;
    bool removedDetective = itState->role == PlayerRole::Detective;

    state_.ticketInventories.erase(playerId);
    state_.players.erase(itState);

    auto itLocal = std::find_if(players_.begin(), players_.end(),
                                [playerId](const PlayerInfo &p) { return p.id == playerId; });
    if (itLocal != players_.end()) {
        players_.erase(itLocal);
    }

    turnManager_.removePlayer(playerId);

    if (turnManager_.getCurrentPlayerId() == -1) {
        state_.currentPlayerId = -1;
    } else {
        state_.currentPlayerId = turnManager_.getCurrentPlayerId();
    }
    state_.round = turnManager_.currentRound();
    state_.isRevealRound = turnManager_.shouldRevealRound(state_.round);

    if (removedMrX) {
        setGameOver(GameOver::Detectives, "Mister X left the game");
    } else if (removedDetective) {
        auto remainingDetective = std::find_if(state_.players.begin(), state_.players.end(),
                                               [](const PlayerInfo &p) { return p.role == PlayerRole::Detective; });
        if (remainingDetective == state_.players.end()) {
            setGameOver(GameOver::MisterX, "Detectives all left");
        }
    }

    return true;
}

void GameSession::setGameOver(GameOver result, const std::string &reason) {
    if (state_.gameOver != GameOver::None) {
        return;
    }
    state_.gameOver = result;
    state_.gameOverReason = reason;
}
