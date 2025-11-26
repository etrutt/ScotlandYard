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
#include "server/game_session.cpp"
#include "server/ticket_manager.cpp"
#include "server/turn_manager.cpp"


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
    for (const auto &player: session.state().players) {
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

TEST(TicketManagerTest, CorrectlyIntitialize) {
    std::vector<PlayerInfo> players(3);
    players[0].id = 1;
    players[0].role = PlayerRole::Detective;
    players[1].id = 2;
    players[1].role = PlayerRole::MisterX;
    players[2].id = 3;
    players[2].role = PlayerRole::Detective;
    players[0].state = players[1].state = players[2].state = PlayerState::InGame;

    TicketManager manager(players);

    EXPECT_EQ(manager.getInventory(1).count(TicketType::Bus), 10);
    EXPECT_EQ(manager.getInventory(1).count(TicketType::S_Bahn), 8);
    EXPECT_EQ(manager.getInventory(1).count(TicketType::Intercity), 4);
    EXPECT_EQ(manager.getInventory(1).count(TicketType::Halbtax), 0);
    EXPECT_EQ(manager.getInventory(1).count(TicketType::Generalabonnement), 0);

    EXPECT_EQ(manager.getInventory(2).count(TicketType::Bus), 3);
    EXPECT_EQ(manager.getInventory(2).count(TicketType::S_Bahn), 3);
    EXPECT_EQ(manager.getInventory(2).count(TicketType::Intercity), 2);
    EXPECT_EQ(manager.getInventory(2).count(TicketType::Halbtax), 2);
    EXPECT_EQ(manager.getInventory(2).count(TicketType::Generalabonnement), 2);

    EXPECT_EQ(manager.getInventory(3).count(TicketType::Bus), 10);
    EXPECT_EQ(manager.getInventory(3).count(TicketType::S_Bahn), 8);
    EXPECT_EQ(manager.getInventory(3).count(TicketType::Intercity), 4);
    EXPECT_EQ(manager.getInventory(3).count(TicketType::Halbtax), 0);
    EXPECT_EQ(manager.getInventory(3).count(TicketType::Generalabonnement), 0);
}

TEST(TicketManagerTest, UseAndGrantTickets) {
    std::vector<PlayerInfo> players(3);
    players[0].id = 1;
    players[0].role = PlayerRole::Detective;
    players[1].id = 2;
    players[1].role = PlayerRole::MisterX;
    players[2].id = 3;
    players[2].role = PlayerRole::Detective;
    players[0].state = players[1].state = players[2].state = PlayerState::InGame;

    TicketManager manager(players);

    EXPECT_FALSE(manager.useTicket(1, TicketType::Halbtax, 1));
    EXPECT_TRUE(manager.useTicket(2, TicketType::Halbtax, 1));
    EXPECT_EQ(manager.getInventory(2).count(TicketType::Halbtax), 1);
    manager.grantTicket(2, TicketType::Halbtax, 1);
    EXPECT_EQ(manager.getInventory(2).count(TicketType::Halbtax), 2);
}

TEST(WinConditionTest, DetectiveWinsByCatchingMrX) {
    // Setup players
    std::vector<PlayerInfo> players;
    PlayerInfo detective;
    detective.id = 10;
    detective.name = "Detective";
    detective.role = PlayerRole::Detective;
    detective.state = PlayerState::Ready;
    detective.position = 41;
    players.push_back(detective);

    PlayerInfo misterX;
    misterX.id = 11;
    misterX.name = "Mister X";
    misterX.role = PlayerRole::MisterX;
    misterX.state = PlayerState::Ready;
    misterX.position = 82;
    players.push_back(misterX);

    GameSession session(players);
    session.start();


    session.updatePlayerPosition(11, 102);
    session.updatePlayerPosition(10, 85);

    EXPECT_TRUE(session.applyMove(11, TicketType::Bus, 103));

    EXPECT_EQ(session.state().currentPlayerId, 10);
    EXPECT_TRUE(session.applyMove(10, TicketType::Bus, 103));

    EXPECT_EQ(session.state().gameOver, GameOver::Detectives);
}

TEST(WinConditionTest, MrXWinsByEvadingAllRounds) {

    std::vector<PlayerInfo> players(2);
    players[0].id = 10;
    players[0].role = PlayerRole::Detective;
    players[0].state = PlayerState::Ready;
    players[1].id = 11;
    players[1].role = PlayerRole::MisterX;
    players[1].state = PlayerState::Ready;

    GameSession session(players);
    session.start();

    const int FINAL_ROUND = 24;
    const int PLAYERS_PER_ROUND = players.size();


    for (int i = 0; i < (FINAL_ROUND - 1) * PLAYERS_PER_ROUND; ++i) {
        session.turnManager().advanceTurn();
    }


    EXPECT_EQ(session.turnManager().currentRound(), FINAL_ROUND);
    EXPECT_EQ(session.state().currentPlayerId, 11);


    EXPECT_TRUE(session.applyMove(11, TicketType::Bus, 101));

    EXPECT_EQ(session.state().currentPlayerId, 10);

    EXPECT_TRUE(session.applyMove(10, TicketType::Bus, 40));
    EXPECT_EQ(session.turnManager().currentRound(), 25);

    EXPECT_EQ(session.state().gameOver, GameOver::MisterX);
}

TEST(WinConditionTest, MrXIsCornered) {
    std::vector<PlayerInfo> players;
    PlayerInfo detectiveA;
    detectiveA.id = 10;
    detectiveA.role = PlayerRole::Detective;
    detectiveA.state = PlayerState::Ready;
    players.push_back(detectiveA);

    PlayerInfo detectiveB;
    detectiveB.id = 12;
    detectiveB.role = PlayerRole::Detective;
    detectiveB.state = PlayerState::Ready;
    players.push_back(detectiveB);

    PlayerInfo misterX;
    misterX.id = 11;
    misterX.role = PlayerRole::MisterX;
    misterX.state = PlayerState::Ready;
    players.push_back(misterX);

    GameSession session(players);
    session.start();


    session.updatePlayerPosition(11, 13); // goes to 4
    session.updatePlayerPosition(10, 22); // goes to 3
    session.updatePlayerPosition(12, 46); // goes to 13


    EXPECT_EQ(session.state().currentPlayerId, 11);
    EXPECT_TRUE(session.applyMove(11, TicketType::Bus, 4));
    EXPECT_EQ(session.state().currentPlayerId, 12);
    EXPECT_TRUE(session.applyMove(12, TicketType::Intercity, 13));
    EXPECT_EQ(session.state().currentPlayerId, 10);
    EXPECT_TRUE(session.applyMove(10, TicketType::S_Bahn, 3));
    EXPECT_EQ(session.state().gameOver, GameOver::Detectives);
}

TEST(WinConditionTest, MrXIsCorneredButNotHisTurn) {
    std::vector<PlayerInfo> players;
    PlayerInfo detectiveA;
    detectiveA.id = 10;
    detectiveA.role = PlayerRole::Detective;
    detectiveA.state = PlayerState::Ready;
    players.push_back(detectiveA);

    PlayerInfo detectiveB;
    detectiveB.id = 12;
    detectiveB.role = PlayerRole::Detective;
    detectiveB.state = PlayerState::Ready;
    players.push_back(detectiveB);

    PlayerInfo misterX;
    misterX.id = 11;
    misterX.role = PlayerRole::MisterX;
    misterX.state = PlayerState::Ready;
    players.push_back(misterX);

    GameSession session(players);
    session.start();


    session.updatePlayerPosition(11, 13); // goes to 4
    session.updatePlayerPosition(10, 3);
    session.updatePlayerPosition(12, 46); // goes to 13


    EXPECT_EQ(session.state().currentPlayerId, 11);
    EXPECT_TRUE(session.applyMove(11, TicketType::Bus, 4));
    EXPECT_EQ(session.state().currentPlayerId, 12);
    EXPECT_TRUE(session.applyMove(12, TicketType::Intercity, 13));
    EXPECT_EQ(session.state().currentPlayerId, 10);

    EXPECT_EQ(session.state().gameOver, GameOver::None);
}

TEST(DoubleMoveLogic, MrXCanApplyDoubleMove) {
    std::vector<PlayerInfo> players;
    PlayerInfo detective;
    detective.id = 10;
    detective.name = "Detective";
    detective.role = PlayerRole::Detective;
    detective.state = PlayerState::Ready;
    players.push_back(detective);

    PlayerInfo misterX;
    misterX.id = 11;
    misterX.name = "Mister X";
    misterX.role = PlayerRole::MisterX;
    misterX.state = PlayerState::Ready;
    players.push_back(misterX);

    GameSession session(players);
    session.start();

    EXPECT_EQ(session.state().currentPlayerId, 11);
    EXPECT_EQ(session.turnManager().isDoubleMove(), false);

    EXPECT_TRUE(session.doubleMove(11));
    EXPECT_EQ(session.turnManager().isDoubleMove(), true);

    EXPECT_TRUE(session.applyMove(11, TicketType::Bus, 101));
    EXPECT_EQ(session.state().players[0].position, 101); // Assuming Mister X is index 1
    EXPECT_EQ(session.state().currentPlayerId, 11);

    EXPECT_EQ(session.turnManager().isDoubleMove(), false);

    EXPECT_TRUE(session.applyMove(11, TicketType::Bus, 100));
    EXPECT_EQ(session.state().players[0].position, 100);
    EXPECT_EQ(session.state().currentPlayerId, 10);
}
TEST(DoubleMoveLogic, DetectiveCantDoubleMove) {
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

    // Turn starts with MrX (ID 11). Detective (ID 10) attempts double move.
    EXPECT_EQ(session.state().currentPlayerId, 11);
    EXPECT_FALSE(session.doubleMove(10));
}
