#ifndef GAME_STATE_HPP
#define GAME_STATE_HPP

#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "shared/game_over.hpp"
#include "shared/map_graph.hpp"
#include "shared/player_info.hpp"
#include "shared/ticket_inventory.hpp"
#include "shared/travel_log.hpp"

/**
 * @brief Minimal snapshot representing the shared game state.
 */
struct GameState {
    int round = 0;
    int currentPlayerId = -1;
    bool started = false;
    bool isRevealRound = false;
    GameOver gameOver = GameOver::None;
    std::vector<PlayerInfo> players;
    TravelLog travelLog;
    std::unordered_map<int, TicketInventory> ticketInventories;
    MapGraph map;

    /**
     * @brief Serialisation omits the map to avoid resending static data.
     */
    friend void to_json(nlohmann::json &json, const GameState &state);
    friend void from_json(const nlohmann::json &json, GameState &state);
};

#endif // GAME_STATE_HPP
