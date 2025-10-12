#ifndef TICKETMANAGER_HPP
#define TICKETMANAGER_HPP

#include "shared/player_info.hpp"
#include "shared/ticket_types.hpp"

/**
 * @class TicketManager
 * @brief Placeholder for tracking ticket counts per player.
 */
class TicketManager {
public:
    TicketManager() = default;

    void consumeTicket(int playerId, TicketType type);
};

#endif // TICKETMANAGER_HPP
