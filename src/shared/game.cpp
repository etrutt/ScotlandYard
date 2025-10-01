#include "shared/game.hpp"

Game::Game() = default;

Game::Game(int numberOfPlayers) {
    gameState.players.reserve(numberOfPlayers);
    for (int i = 0; i < numberOfPlayers; ++i) {
        gameState.players.push_back({"Player " + std::to_string(i + 1)});
    }
}

void Game::startGame() { gameState.started = true; }

bool Game::hasStarted() const { return gameState.started; }

std::string Game::serializeGameState() const { return nlohmann::json(gameState).dump(); }

void Game::deserializeGameState(const std::string &serializedState) {
    gameState = nlohmann::json::parse(serializedState).get<GameState>();
}
