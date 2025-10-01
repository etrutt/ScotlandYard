#include <gtest/gtest.h>

#include "shared/game.hpp"

TEST(GameTest, InitializesPlayers) {
    Game game(2);
    ASSERT_EQ(game.gameState.players.size(), 2);
    EXPECT_EQ(game.gameState.players.front().name, "Player 1");
}

TEST(GameTest, StartSetsFlag) {
    Game game;
    EXPECT_FALSE(game.hasStarted());
    game.startGame();
    EXPECT_TRUE(game.hasStarted());
}

TEST(GameTest, SerializeDeserializeRoundtrip) {
    Game game(1);
    game.startGame();

    auto serialized = game.serializeGameState();

    Game copy;
    copy.deserializeGameState(serialized);

    EXPECT_TRUE(copy.hasStarted());
    ASSERT_EQ(copy.gameState.players.size(), 1);
    EXPECT_EQ(copy.gameState.players.front().name, "Player 1");
}
