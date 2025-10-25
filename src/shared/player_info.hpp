#ifndef PLAYER_INFO_HPP
#define PLAYER_INFO_HPP

#include <string>

#include <nlohmann/json.hpp>

#include "map_graph.hpp"
#include "shared/player_types.hpp"

/**
 * @brief Lightweight snapshot of a player's lobby information shared between client and server.
 */
struct PlayerInfo {
    int id = -1;
    std::string name;
    PlayerState state = PlayerState::Lobby;
    PlayerRole role = PlayerRole::None;

    int position = 0;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(PlayerInfo, id, name, state, role, position)
};

#endif // PLAYER_INFO_HPP
