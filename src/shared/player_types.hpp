#ifndef PLAYER_TYPES_HPP
#define PLAYER_TYPES_HPP

#include <array>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

/**
 * @brief Represents the lifecycle state of a player while in the lobby/game.
 */
enum class PlayerState {
    Lobby,
    Ready,
    InGame,
    Disconnected,
};

NLOHMANN_JSON_SERIALIZE_ENUM(PlayerState, {{PlayerState::Lobby, "lobby"},
                                           {PlayerState::Ready, "ready"},
                                           {PlayerState::InGame, "in_game"},
                                           {PlayerState::Disconnected, "disconnected"}})

/**
 * @brief Possible role preferences before the game or the assigned role during the game.
 */
enum class PlayerRole {
    None,
    MisterX,
    Detective,
};

NLOHMANN_JSON_SERIALIZE_ENUM(PlayerRole, {{PlayerRole::None, "none"},
                                          {PlayerRole::MisterX, "mister_x"},
                                          {PlayerRole::Detective, "detective"}})

/**
 * @brief Returns compile-time list of all available roles.
 */
inline constexpr std::array<PlayerRole, 3> allPlayerRoles = {
        PlayerRole::None,
        PlayerRole::MisterX,
        PlayerRole::Detective,
};

/**
 * @brief Maps a role enum value to the label shown in the UI.
 */
inline std::string playerRoleDisplayName(PlayerRole role) {
    switch (role) {
        case PlayerRole::None:
            return "None";
        case PlayerRole::MisterX:
            return "Mister X";
        case PlayerRole::Detective:
            return "Detective";
    }
    throw std::logic_error("Unhandled PlayerRole value");
}

/**
 * @brief Converts a user-facing label back to the role enum.
 */
inline PlayerRole playerRoleFromDisplayName(const std::string &label) {
    if (label == "None")
        return PlayerRole::None;
    if (label == "Mister X")
        return PlayerRole::MisterX;
    if (label == "Detective")
        return PlayerRole::Detective;

    throw std::invalid_argument("Unknown role label: " + label);
}

#endif // PLAYER_TYPES_HPP
