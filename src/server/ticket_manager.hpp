#ifndef TICKETMANAGER_HPP
#define TICKETMANAGER_HPP

#include <unordered_map>
#include <vector>

#include "shared/player_info.hpp"
#include "shared/ticket_inventory.hpp"

/**
 * @class TicketManager
 * @brief Owns the ticket stock for each player and enforces consumption rules.
 */
class TicketManager {
public:
    TicketManager() = default;
    explicit TicketManager(const std::vector<PlayerInfo> &players);

    /**
     * @brief Returns true if the player has at least one ticket of the given type.
     */
    bool ticketAvailable(int playerId, TicketType type) const;

    /**
     * @brief Deducts tickets from the given player if available.
     */
    bool useTicket(int playerId, TicketType type, int amount = 1);

    /**
     * @brief Grants additional tickets (e.g. share or refund) to a player.
     */
    void grantTicket(int playerId, TicketType type, int amount = 1);

    /**
     * @brief Returns the stored inventory for the requested player.
     */
    TicketInventory getInventory(int playerId) const;

private:
    std::unordered_map<int, TicketInventory> tickets_;
};

#endif // TICKETMANAGER_HPP
