#ifndef TICKETMANAGER_HPP
#define TICKETMANAGER_HPP

#include <unordered_map>
#include <vector>

#include "shared/player_info.hpp"
#include "shared/tickets.hpp"

/**
 * @class TicketManager
 * @brief Placeholder for tracking ticket counts per player.
 */
class TicketManager {
public:
    TicketManager() = default;
    explicit TicketManager(const std::vector<PlayerInfo> &players);

    bool available(int playerId, TicketType type) const;
    void consume(int playerId, TicketType type);
    TicketInventory getInventory(int playerId);

private:
    std::unordered_map<int, TicketInventory> tickets_;
};

#endif // TICKETMANAGER_HPP
