#ifndef GAMESESSION_HPP
#define GAMESESSION_HPP

#include <memory>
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
    explicit GameSession(std::vector<std::shared_ptr<PlayerInfo>> players);

    void start();

private:
    std::vector<std::shared_ptr<PlayerInfo>> players_;
    GameState state_;
    TurnManager turnManager_;
    TicketManager ticketManager_;
};

#endif // GAMESESSION_HPP
