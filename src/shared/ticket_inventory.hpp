#ifndef TICKET_INVENTORY_HPP
#define TICKET_INVENTORY_HPP

#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
/**
 * @enum TicketType
 * @brief Ticket types available in the game.
 *
 * Aliases mirror the German naming used in the board game to keep the UI familiar.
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
 * @struct TicketInventory
 * @brief Mutable helper storing ticket balances per player.
 */
struct TicketInventory {
    TicketInventory();

    /**
     * @brief Returns the number of tickets for the supplied type.
     *
     * Missing entries are treated as zero.
     */
    int count(TicketType type) const;

    /**
     * @brief Assigns an absolute amount of tickets for the supplied type.
     *
     * Overwrites whatever value existed before.
     */
    void set(TicketType type, int amount);

    /**
     * @brief Consumes tickets if the inventory holds enough copies.
     *
     * Returns false when the subtraction would drive the count negative.
     */
    bool spend(TicketType type, int amount = 1);

    /**
     * @brief Refunds tickets back into the inventory.
     *
     * Creates the entry if it does not exist yet.
     */
    void refund(TicketType type, int amount = 1);

    int &operator[](TicketType type);
    int operator[](TicketType type) const;

    std::unordered_map<TicketType, int> tickets;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(TicketInventory, tickets)
};

#endif // TICKET_INVENTORY_HPP
