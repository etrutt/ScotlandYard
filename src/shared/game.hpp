#ifndef GAME_HPP
#define GAME_HPP

#include <nlohmann/json.hpp>
#include <string>
#include <vector>

struct Player {
    std::string name;
};

struct GameState {
    std::vector<Player> players;
    bool started = false;
};

class Game {
public:
    Game();
    explicit Game(int numberOfPlayers);

    void startGame();
    bool hasStarted() const;

    std::string serializeGameState() const;
    void deserializeGameState(const std::string &serializedState);

    GameState gameState;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Player, name)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(GameState, players, started)

#endif // GAME_HPP
