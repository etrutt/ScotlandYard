#ifndef TICKET_INVENTORY_HPP
#define TICKET_INVENTORY_HPP

#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
/**
<<<<<<< HEAD
 * @enum TicketType
 * @brief Ticket types available in the game.
 *
 * Aliases mirror the German naming used in the board game to keep the UI familiar.
=======
 * @brief Enumeration of ticket types used in Scotland Yard.
>>>>>>> develop
 */
enum class TicketType { Bus, S_Bahn, Intercity, Halbtax, Generalabonnement };

NLOHMANN_JSON_SERIALIZE_ENUM(TicketType, {
                                                 {TicketType::Bus, "bus"},
                                                 {TicketType::S_Bahn, "s_bahn"},
                                                 {TicketType::Intercity, "ic"},
                                                 {TicketType::Halbtax, "halbtax"},
                                                 {TicketType::Generalabonnement, "ga"},
                                         })

std::ostream &operator<<(std::ostream &os, TicketType type);

inline std::string ticketTypeToString(TicketType type) {
    switch (type) {
        case TicketType::Bus:
            return "Bus";
        case TicketType::S_Bahn:
            return "SBahn";
        case TicketType::Intercity:
            return "IC";
        case TicketType::Halbtax:
            return "HalbTax";
        case TicketType::Generalabonnement:
            return "GA";
        default:
            return "Bus";
    }
}
/**
<<<<<<< HEAD
 * @struct TicketInventory
 * @brief Mutable helper storing ticket balances per player.
 *
 * The container is intentionally lightweight so we can attach one to every player inside GameState.
=======
 * @brief Tracks ticket stock for a single player or a pool.
>>>>>>> develop
 */
struct TicketInventory {
    TicketInventory();

    /**
<<<<<<< HEAD
     * @brief Returns the number of tickets for the supplied type.
     *
     * Missing entries are treated as zero.
=======
     * @brief Returns the amount of tickets for the supplied type.
>>>>>>> develop
     */
    int count(TicketType type) const;

    /**
     * @brief Assigns an absolute amount of tickets for the supplied type.
<<<<<<< HEAD
     *
     * Overwrites whatever value existed before.
=======
>>>>>>> develop
     */
    void set(TicketType type, int amount);

    /**
<<<<<<< HEAD
     * @brief Consumes tickets if the inventory holds enough copies.
     *
     * Returns false when the subtraction would drive the count negative.
=======
     * @brief Decrements the ticket pool when a player consumes a ticket.
>>>>>>> develop
     */
    bool spend(TicketType type, int amount = 1);

    /**
<<<<<<< HEAD
     * @brief Refunds tickets back into the inventory.
     *
     * Creates the entry if it does not exist yet.
=======
     * @brief Replenishes tickets, typically when detectives capture Mr. X.
>>>>>>> develop
     */
    void refund(TicketType type, int amount = 1);

    int &operator[](TicketType type);
    int operator[](TicketType type) const;

    std::unordered_map<TicketType, int> tickets;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(TicketInventory, tickets)
};

#endif // TICKET_INVENTORY_HPP
