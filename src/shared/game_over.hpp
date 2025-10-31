#ifndef GAME_OVER_HPP
#define GAME_OVER_HPP

#include <nlohmann/json.hpp>

/**
<<<<<<< HEAD
 * @enum GameOver
 * @brief Enumerates the terminal game outcomes for the session.
 *
 * Values align with the legacy protocol integers to simplify backwards compatibility.
=======
 * @brief Enumerates the terminal game outcomes.
>>>>>>> develop
 */
enum class GameOver {
    MisterX = -1,
    None = 0,
    Detectives = 1,
};

inline void to_json(nlohmann::json &json, GameOver state) { json = static_cast<int>(state); }

inline void from_json(const nlohmann::json &json, GameOver &state) {
    const int raw = json.get<int>();
    switch (raw) {
        case -1:
            state = GameOver::MisterX;
            break;
        case 0:
            state = GameOver::None;
            break;
        case 1:
            state = GameOver::Detectives;
            break;
        default:
            state = GameOver::None;
            break;
    }
}

#endif // GAME_OVER_HPP
