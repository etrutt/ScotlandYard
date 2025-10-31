#ifndef PLAYER_TYPES_HPP
#define PLAYER_TYPES_HPP

#include <array>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

/**
 * @enum PlayerState
 * @brief Lifecycle stages a player can occupy across lobby and game.
 *
 * Used by both the lobby UI and server-side state machine.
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
<<<<<<< HEAD
 * @enum PlayerRole
 * @brief Roles a player may assume in a Scotland Yard match.
 *
 * Works hand in hand with TicketInventory to determine available moves.
=======
 * @brief Possible roles the client while playing the game.
>>>>>>> develop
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
 * @brief Compile-time list of all available player roles.
 */
inline constexpr std::array<PlayerRole, 3> allPlayerRoles = {
        PlayerRole::None,
        PlayerRole::MisterX,
        PlayerRole::Detective,
};

/**
 * @brief Maps a role enum value to its user-facing label.
 *
 * UI components rely on this helper to avoid hardcoding strings multiple times.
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
 * @brief Converts a user-facing label back to the matching role enum.
 *
 * Throws if the label is unknown so callers surface the validation issue to the user.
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
