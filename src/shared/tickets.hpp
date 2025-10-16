#ifndef TICKET_TYPES_HPP
#define TICKET_TYPES_HPP

#include <unordered_map>

// TODO: Refine structure
/**
 * @brief Enumeration of ticket types used in Scotland Yard.
 */
enum class TicketType { Bus, S_Bahn, Intercity, Halbtax, Generalabonnement };

/**
 * @brief Placeholder for tracking ticket counts per player.
 */
struct TicketInventory {
    std::unordered_map<TicketType, int> amount;

    int &operator[](const TicketType type) { return amount[type]; }
    int operator[](const TicketType type) const { return amount.find(type)->second; }
};

#endif // TICKET_TYPES_HPP
