#ifndef TRAVEL_LOG_HPP
#define TRAVEL_LOG_HPP

#include <vector>

#include "shared/tickets.hpp"

/**
 * @brief Captures a single entry from Mr. X's travel history.
 */
struct TravelLogEntry {
    int round = 0;
    TicketType ticket = TicketType::Bus;
    bool revealed = false;
};

/**
 * @brief Placeholder structure for the complete travel log.
 */
class TravelLog {
public:
    std::vector<TravelLogEntry> entries;
};

#endif // TRAVEL_LOG_HPP
