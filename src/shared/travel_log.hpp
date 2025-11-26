#ifndef TRAVEL_LOG_HPP
#define TRAVEL_LOG_HPP

#include <algorithm>
#include <optional>
#include <vector>

#include <nlohmann/json.hpp>

#include "shared/ticket_inventory.hpp"

/**
 * @struct TravelLogEntry
 * @brief Captures a single move within Mr. X's travel history.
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
 * @class TravelLog
 * @brief Records Mr. X's travel history and manages the reveal schedule detectives rely on.
 *
 * Each entry tracks whether detectives are currently allowed to see the destination. Reveal markers are driven by the
 * server's turn logic.
 */
class TravelLog {
public:
    TravelLog();

    /**
     * @brief Stores or overwrites the move that happened in the given round.
     *
     * Automatically marks the entry as hidden; revealUpTo() flips the flag later.
     */
    void recordMove(int round, int playerId, int destination, TicketType ticket, bool reveal = false);

    /**
     * @brief Marks all entries up to and including the round as revealed.
     */
    void revealUpTo(int round);

    /**
     * @brief Returns the entry recorded for a specific round if any.
     *
     * Keeps hidden entries hidden—callers still need to check the revealed flag.
     */
    std::optional<TravelLogEntry> entryForRound(int round) const;

    /**
     * @brief Returns the subset of entries currently visible to detectives.
     *
     * Useful for client rendering without exposing unrevealed information.
     */
    std::vector<TravelLogEntry> revealedEntries() const;

    /**
     * @brief Immutable access to the full chronological log.
     */
    const std::vector<TravelLogEntry> &entries() const { return entries_; }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(TravelLog, entries_)

private:
    std::vector<TravelLogEntry> entries_;
};

#endif // TRAVEL_LOG_HPP
