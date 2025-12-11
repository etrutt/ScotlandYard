#include "shared/travel_log.hpp"

TravelLog::TravelLog() : entries_(std::vector<TravelLogEntry>()) {}


void TravelLog::recordMove(int round, int playerId, int destination, TicketType ticket, bool reveal) {
    // Assumes round is one indexed.
    if (entries_.size() >= round) {
        entries_.at(round - 1) = {round, playerId, ticket, destination, reveal};
    } else {
        entries_.push_back({round, playerId, ticket, destination, reveal});
    }
}

void TravelLog::revealUpTo(int round) {
    for (int i = 0; i < entries_.size() && i < round; ++i) {
        entries_[i].revealed = true;
    }
}

std::optional<TravelLogEntry> TravelLog::entryForRound(int round) const {
    auto EntryIt = std::find_if(entries_.begin(), entries_.end(),
                                [round](const TravelLogEntry &entry) { return entry.round == round; });
    if (EntryIt != entries_.end()) {
        return *EntryIt;
    }
    return std::nullopt;
}

std::vector<TravelLogEntry> TravelLog::revealedEntries() const {
    std::vector<TravelLogEntry> revealed;

    std::copy_if(entries_.begin(), entries_.end(), std::back_inserter(revealed),
                 [](const TravelLogEntry &entry) { return entry.revealed; });

    return revealed;
}
