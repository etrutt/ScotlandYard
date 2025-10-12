#ifndef TICKET_TYPES_HPP
#define TICKET_TYPES_HPP

// TODO: Refine structure
/**
 * @brief Enumeration of ticket types used in Scotland Yard.
 */
enum class TicketType { Bus, S_Bahn, Intercity, Halbtax, Generalabonnement };

/**
 * @brief Placeholder for tracking ticket counts per player.
 */
struct TicketInventory {
    int taxi = 0;
    int bus = 0;
    int underground = 0;
    int doubleMove = 0;
    int secret = 0;
};

#endif // TICKET_TYPES_HPP
