#include "shared/travel_log.hpp"

TravelLog::TravelLog() : entries_(std::vector<TravelLogEntry>()) {}


void TravelLog::recordMove(int round, int playerId, int destination, TicketType ticket) {
    (void) round;
    (void) playerId;
    (void) destination;
    (void) ticket;
}

void TravelLog::revealUpTo(int round) { (void) round; }

std::optional<TravelLogEntry> TravelLog::entryForRound(int round) const {
    (void) round;
    return std::nullopt;
}

std::vector<TravelLogEntry> TravelLog::revealedEntries() const { return {}; }
