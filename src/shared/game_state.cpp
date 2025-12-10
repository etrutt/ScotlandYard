#include "shared/game_state.hpp"


void to_json(nlohmann::json &json, const GameState &state) {
    // Map stays local on each process and is not transmitted.
    json = nlohmann::json{{"round", state.round},
                          {"current_player_id", state.currentPlayerId},
                          {"started", state.started},
                          {"is_reveal_round", state.isRevealRound},
                          {"game_over", state.gameOver},
                          {"game_over_reason", state.gameOverReason},
                          {"players", state.players},
                          {"travel_log", state.travelLog},
                          {"ticket_inventory", state.ticketInventories}};
}

void from_json(const nlohmann::json &json, GameState &state) {
    json.at("round").get_to(state.round);
    json.at("current_player_id").get_to(state.currentPlayerId);
    json.at("started").get_to(state.started);
    json.at("is_reveal_round").get_to(state.isRevealRound);
    json.at("game_over").get_to(state.gameOver);
    if (json.contains("game_over_reason")) {
        json.at("game_over_reason").get_to(state.gameOverReason);
    } else {
        state.gameOverReason.clear();
    }
    json.at("players").get_to(state.players);
    json.at("travel_log").get_to(state.travelLog);
    json.at("ticket_inventory").get_to(state.ticketInventories);

    // Map stays local on each process and is not transmitted.
    state.map = MapGraph{};
}
