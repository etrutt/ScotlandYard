#ifndef GAMESESSION_HPP
#define GAMESESSION_HPP

#include <vector>

#include "server/TicketManager.hpp"
#include "server/TurnManager.hpp"
#include "shared/game.hpp"
#include "shared/player_info.hpp"

/**
 * @class GameSession
 * @brief Placeholder for the in-progress Scotland Yard match logic.
 */
class GameSession {
public:
    explicit GameSession(std::vector<PlayerInfo> players);

    void start();

private:
    std::vector<PlayerInfo> players_;
    GameState state_;
    TurnManager turnManager_;
    TicketManager ticketManager_;
};

#endif // GAMESESSION_HPP
