#ifndef TRAVEL_LOG_HPP
#define TRAVEL_LOG_HPP

#include <algorithm>
#include <optional>
#include <vector>

#include <nlohmann/json.hpp>

#include "shared/ticket_inventory.hpp"

/**
 * @brief Captures a single entry from Mr. X's travel history.
 */
struct TravelLogEntry {
    int round = 0;
    int playerId = -1;
    TicketType ticket = TicketType::Bus;
    int destination = -1;
    bool revealed = false;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(TravelLogEntry, round, playerId, ticket, destination, revealed)
};

/**
 * @brief Tracks the sequential travel history for Mr. X and reveal windows.
 */
class TravelLog {
public:
    TravelLog();
    /**
     * @brief Store or overwrite the move that happened in the given round.
     */
    void recordMove(int round, int playerId, int destination, TicketType ticket);

    /**
     * @brief Reveal all entries up to and including the given round.
     */
    void revealUpTo(int round);

    /**
     * @brief Returns the entry recorded for a specific round if any.
     */
    std::optional<TravelLogEntry> entryForRound(int round) const;

    /**
     * @brief Returns the subset of entries that are currently revealed.
     */
    std::vector<TravelLogEntry> revealedEntries() const;

    /**
     * @brief Immutable access to the full log in chronological order.
     */
    const std::vector<TravelLogEntry> &entries() const { return entries_; }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(TravelLog, entries_)

private:
    std::vector<TravelLogEntry> entries_;
};

#endif // TRAVEL_LOG_HPP
