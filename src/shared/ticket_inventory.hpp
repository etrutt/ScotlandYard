#ifndef TICKET_INVENTORY_HPP
#define TICKET_INVENTORY_HPP

#include <nlohmann/json.hpp>
#include <unordered_map>

/**
 * @brief Enumeration of ticket types used in Scotland Yard.
 */
enum class TicketType { Bus, S_Bahn, Intercity, Halbtax, Generalabonnement };

NLOHMANN_JSON_SERIALIZE_ENUM(TicketType, {
                                                 {TicketType::Bus, "bus"},
                                                 {TicketType::S_Bahn, "s_bahn"},
                                                 {TicketType::Intercity, "ic"},
                                                 {TicketType::Halbtax, "halbtax"},
                                                 {TicketType::Generalabonnement, "ga"},
                                         })

/**
 * @brief Tracks ticket stock for a single player or a pool.
 */
struct TicketInventory {
    TicketInventory();

    /**
     * @brief Returns the amount of tickets for the supplied type.
     */
    int count(TicketType type) const;

    /**
     * @brief Assigns an absolute amount of tickets for the supplied type.
     */
    void set(TicketType type, int amount);

    /**
     * @brief Decrements the ticket pool when a player consumes a ticket.
     */
    bool spend(TicketType type, int amount = 1);

    /**
     * @brief Replenishes tickets, typically when detectives capture Mr. X.
     */
    void refund(TicketType type, int amount = 1);

    int &operator[](TicketType type);
    int operator[](TicketType type) const;

    std::unordered_map<TicketType, int> tickets;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(TicketInventory, tickets)
};

#endif // TICKET_INVENTORY_HPP
