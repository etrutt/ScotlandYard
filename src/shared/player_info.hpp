#ifndef PLAYER_INFO_HPP
#define PLAYER_INFO_HPP

#include <string>

#include <nlohmann/json.hpp>

#include "shared/player_types.hpp"

/**
 * @brief Lightweight snapshot of a player's lobby state shared between client and server.
 */
struct PlayerInfo {
    int id = -1;
    std::string name;
    PlayerState state = PlayerState::Lobby;
    PlayerRole role = PlayerRole::None;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(PlayerInfo, id, name, state, role)
};

#endif // PLAYER_INFO_HPP
