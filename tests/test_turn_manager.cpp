#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

#include "server/turn_manager.hpp"
#include "shared/game_state.hpp"
#include "shared/map_graph.hpp"
#include "shared/player_info.hpp"
#include "shared/ticket_inventory.hpp"


TEST(TurnManagerTest, CyclesPlayersAndRound) {
    std::vector<PlayerInfo> players(3);
    players[0].id = 1;
    players[1].id = 2;
    players[2].id = 3;
    players[0].state = players[1].state = players[2].state = PlayerState::InGame;

    TurnManager manager(players);
    EXPECT_EQ(manager.getCurrentPlayerId(), 1);
    EXPECT_EQ(manager.currentRound(), 1);

    manager.advanceTurn();
    EXPECT_EQ(manager.getCurrentPlayerId(), 2);
    EXPECT_EQ(manager.currentRound(), 1);

    manager.advanceTurn();
    EXPECT_EQ(manager.getCurrentPlayerId(), 3);
    EXPECT_EQ(manager.currentRound(), 1);

    manager.advanceTurn();
    EXPECT_EQ(manager.getCurrentPlayerId(), 1);
    EXPECT_EQ(manager.currentRound(), 2);
}


TEST(TurnManagerTest, SkipsDisconnectedPlayers) {
    std::vector<PlayerInfo> players(4);
    players[0].id = 1;
    players[0].state = PlayerState::InGame;

    players[1].id = 2;
    players[1].state = PlayerState::Disconnected; // Should be skipped

    players[2].id = 3;
    players[2].state = PlayerState::InGame;

    players[3].id = 4;
    players[3].state = PlayerState::Disconnected; // Should be skipped

    TurnManager manager(players);

    // Should start with Player 1
    EXPECT_EQ(manager.getCurrentPlayerId(), 1);

    // Advance should skip Player 2 (Disconnected) and land on Player 3
    manager.advanceTurn();
    EXPECT_EQ(manager.getCurrentPlayerId(), 3);

    // Advance should skip Player 4 and wrap back to Player 1
    manager.advanceTurn();
    EXPECT_EQ(manager.getCurrentPlayerId(), 1);
    EXPECT_EQ(manager.currentRound(), 2);
}

TEST(TurnManagerTest, DoubleMoveLogic) {
    std::vector<PlayerInfo> players(2);
    players[0].id = 1; // e.g., Mister X
    players[1].id = 2; // e.g., Detective
    players[0].state = players[1].state = PlayerState::InGame;

    TurnManager manager(players);

    // Initial check
    EXPECT_EQ(manager.getCurrentPlayerId(), 1);
    EXPECT_EQ(manager.currentRound(), 1);
    EXPECT_FALSE(manager.isDoubleMove());
    EXPECT_FALSE(manager.wasDoubleMove());

    // 1. Activate Double Move
    manager.handleDoubleMove();
    EXPECT_TRUE(manager.isDoubleMove());

    // 2. Advance Turn (Processing the first part of Double Move)
    // Logic: Increases round, keeps same player, clears active flag, sets history flag
    manager.advanceTurn();

    EXPECT_EQ(manager.getCurrentPlayerId(), 1); // Player ID should NOT change
    EXPECT_EQ(manager.currentRound(), 2); // Round should increment
    EXPECT_FALSE(manager.isDoubleMove()); // Active flag consumed
    EXPECT_TRUE(manager.wasDoubleMove()); // History flag set

    // 3. Advance Turn (Processing the second part / Standard move)
    // Logic: Standard turn advance, clears history flag
    manager.advanceTurn();

    EXPECT_EQ(manager.getCurrentPlayerId(), 2); // Moves to next player
    EXPECT_EQ(manager.currentRound(), 2);
    EXPECT_FALSE(manager.wasDoubleMove()); // History flag cleared
}

TEST(TurnManagerTest, ResetFunctionality) {
    std::vector<PlayerInfo> players(2);
    players[0].id = 1;
    players[1].id = 2;
    players[0].state = players[1].state = PlayerState::InGame;

    TurnManager manager(players);


    manager.advanceTurn();
    manager.advanceTurn();
    EXPECT_EQ(manager.currentRound(), 2);


    std::vector<PlayerInfo> newPlayers(1);
    newPlayers[0].id = 99;
    newPlayers[0].state = PlayerState::InGame;


    manager.reset(newPlayers);


    EXPECT_EQ(manager.getCurrentPlayerId(), 99);
    EXPECT_EQ(manager.currentRound(), 1);
}

TEST(TurnManagerTest, RoundRevealBoundaries) {
    std::vector<PlayerInfo> players(1);
    players[0].id = 1;
    players[0].state = PlayerState::InGame;
    TurnManager manager(players);


    EXPECT_FALSE(manager.shouldRevealRound(0));
    EXPECT_FALSE(manager.shouldRevealRound(-1));

    EXPECT_TRUE(manager.shouldRevealRound(3));
    EXPECT_FALSE(manager.shouldRevealRound(2));
}

TEST(TurnManagerTest, HandlesEmptyPlayerList) {
    std::vector<PlayerInfo> emptyPlayers;
    TurnManager manager(emptyPlayers);

    EXPECT_EQ(manager.getCurrentPlayerId(), -1);
    EXPECT_EQ(manager.currentRound(), 0);

    manager.advanceTurn();
    EXPECT_EQ(manager.getCurrentPlayerId(), -1);
}
