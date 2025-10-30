#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

#include "server/game_session.hpp"
#include "server/turn_manager.hpp"
#include "shared/game_state.hpp"
#include "shared/map_graph.hpp"
#include "shared/player_info.hpp"
#include "shared/ticket_inventory.hpp"

// Pull in the minimal server-side implementation needed for unit testing.
#include "server/chat_service.cpp"
#include "server/ticket_manager.cpp"
#include "server/turn_manager.cpp"
#include "server/game_session.cpp"

TEST(MapGraphTest, AssignsMisterXPosition) {
    MapGraph graph;
    int idx = 0;
    EXPECT_EQ(graph.assign_starting_position(PlayerRole::MisterX, idx), 82);
}

TEST(MapGraphTest, AssignsDetectivePosition) {
    MapGraph graph;
    int idx = 0;
    EXPECT_EQ(graph.assign_starting_position(PlayerRole::Detective, idx), 41);
}

TEST(PlayerInfoTest, SerializesRoundtrip) {
    PlayerInfo info;
    info.id = 7;
    info.name = "Alice";
    info.state = PlayerState::Ready;
    info.role = PlayerRole::Detective;
    info.position = 42;

    nlohmann::json json = info;
   auto copy = json.get<PlayerInfo>();

    EXPECT_EQ(copy.id, 7);
    EXPECT_EQ(copy.name, "Alice");
    EXPECT_EQ(copy.state, PlayerState::Ready);
    EXPECT_EQ(copy.role, PlayerRole::Detective);
    EXPECT_EQ(copy.position, 42);
}

TEST(MapGraphTest, ContainsExpectedConnections) {
    MapGraph graph;
    const auto fromMrX = graph.getConnections(82);

    auto hasBusTo101 = std::any_of(fromMrX.begin(), fromMrX.end(), [](const MapGraph::Connection &conn) {
        return conn.destination == 101 && conn.via == TicketType::Bus;
    });
    EXPECT_TRUE(hasBusTo101);

    auto hasSbahnTo100 = std::any_of(fromMrX.begin(), fromMrX.end(), [](const MapGraph::Connection &conn) {
        return conn.destination == 100 && conn.via == TicketType::S_Bahn;
    });
    EXPECT_TRUE(hasSbahnTo100);
}

TEST(MapGraphTest, ReturnsEmptyConnectionsForInvalidNode) {
    MapGraph graph;
    EXPECT_TRUE(graph.getConnections(-5).empty());
    EXPECT_TRUE(graph.getConnections(9999).empty());
}

TEST(GameSessionTest, ApplyMoveAcceptsValidMisterXMove) {
    std::vector<PlayerInfo> players;
    PlayerInfo detective;
    detective.id = 0;
    detective.name = "Detective";
    detective.role = PlayerRole::Detective;
    detective.state = PlayerState::Ready;
    players.push_back(detective);

    PlayerInfo misterX;
    misterX.id = 1;
    misterX.name = "Mister X";
    misterX.role = PlayerRole::MisterX;
    misterX.state = PlayerState::Ready;
    players.push_back(misterX);

    GameSession session(players);
    session.start();

    EXPECT_EQ(session.state().currentPlayerId, 1);
    EXPECT_TRUE(session.applyMove(1, TicketType::Bus, 101));
    EXPECT_TRUE(session.applyMove(1, TicketType::Generalabonnement, 100));
    EXPECT_FALSE(session.applyMove(1, TicketType::Bus, 999));
}

TEST(GameSessionTest, RejectsMovesWhenNotPlayersTurn) {
    std::vector<PlayerInfo> players(2);
    players[0].id = 10;
    players[0].name = "DetA";
    players[0].role = PlayerRole::Detective;
    players[0].state = PlayerState::Ready;
    players[1].id = 11;
    players[1].name = "MrX";
    players[1].role = PlayerRole::MisterX;
    players[1].state = PlayerState::Ready;

    GameSession session(players);
    session.start();

    EXPECT_EQ(session.state().currentPlayerId, 11);
    EXPECT_FALSE(session.applyMove(10, TicketType::Bus, 41));
}

TEST(GameSessionTest, AssignsUniqueDetectiveStartingPositions) {
    std::vector<PlayerInfo> players;
    for (int i = 0; i < 4; ++i) {
        PlayerInfo detective;
        detective.id = i;
        detective.role = PlayerRole::Detective;
        detective.state = PlayerState::Ready;
        players.push_back(detective);
    }
    PlayerInfo mrX;
    mrX.id = 99;
    mrX.role = PlayerRole::MisterX;
    mrX.state = PlayerState::Ready;
    players.push_back(mrX);

    GameSession session(players);
    session.start();

    std::vector<int> detectivePositions;
    for (const auto &player : session.state().players) {
        if (player.role == PlayerRole::Detective) {
            detectivePositions.push_back(player.position);
        }
    }

    std::sort(detectivePositions.begin(), detectivePositions.end());
    auto uniqueEnd = std::unique(detectivePositions.begin(), detectivePositions.end());
    EXPECT_EQ(uniqueEnd, detectivePositions.end());
}

TEST(TurnManagerTest, CyclesPlayersAndRounds) {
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
