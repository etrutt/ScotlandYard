#ifndef GAME_HPP
#define GAME_HPP

#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "map_graph.hpp"
#include "player_info.hpp"
#include "tickets.hpp"
#include "travel_log.hpp"

struct GameState {
    int round;
    std::vector<PlayerInfo> players;
    bool started = false;
    std::unique_ptr<const MapGraph> map;
    TravelLog travelLog;
    TicketInventory ticketInventory;
};

#endif // GAME_HPP
