#include <gtest/gtest.h>

#include <algorithm>
#include <memory>
#include <thread>
#include <vector>

#include "server/chat_service.hpp"
#include "server/game_session.hpp"
#include "server/lobby_manager.hpp"
#include "server/player_directory.hpp"

#include "server/turn_manager.hpp"
#include "shared/game_state.hpp"
#include "shared/map_graph.hpp"
#include "shared/player_info.hpp"
#include "shared/ticket_inventory.hpp"


// Pull in the minimal server-side implementation needed for unit testing.
#include "server/chat_service.cpp"
#include "server/game_session.cpp"
#include "server/lobby_manager.cpp"
#include "server/player_directory.cpp"
#include "server/ticket_manager.cpp"
#include "server/turn_manager.cpp"


const PlayerInfo *getPlayer(const GameState &state, int id) {
    for (const auto &p: state.players) {
        if (p.id == id)
            return &p;
    }
    return nullptr;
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
    session.start(GameEdition::ORIGINAL);
    MapGraph map;
    map.set_GameEdition(GameEdition::ORIGINAL);

    const auto *mrX = getPlayer(session.state(), 1);
    ASSERT_NE(mrX, nullptr);
    EXPECT_EQ(session.state().currentPlayerId, mrX->id);

    const auto connections = map.getConnections(mrX->position);
    ASSERT_FALSE(connections.empty());
    const auto &validMove = connections.front();

    EXPECT_TRUE(session.applyMove(mrX->id, validMove.via, validMove.destination));
    EXPECT_FALSE(session.applyMove(mrX->id, validMove.via, map.num_nodes + 999));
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
    session.start(GameEdition::ORIGINAL);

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
    session.start(GameEdition::ORIGINAL);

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
    session.start(GameEdition::ORIGINAL);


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
    session.start(GameEdition::ORIGINAL);
    MapGraph map;
    map.set_GameEdition(GameEdition::ORIGINAL);

    const int FINAL_ROUND = 24;
    const int PLAYERS_PER_ROUND = players.size();


    for (int i = 0; i < (FINAL_ROUND - 1) * PLAYERS_PER_ROUND; ++i) {
        session.turnManager().advanceTurn();
    }


    EXPECT_EQ(session.turnManager().currentRound(), FINAL_ROUND);
    EXPECT_EQ(session.state().currentPlayerId, 11);

    const auto *mrX = getPlayer(session.state(), 11);
    ASSERT_NE(mrX, nullptr);
    auto mrXConnections = map.getConnections(mrX->position);
    ASSERT_FALSE(mrXConnections.empty());
    const auto &mrXMove = mrXConnections.front();

    EXPECT_TRUE(session.applyMove(11, mrXMove.via, mrXMove.destination));

    EXPECT_EQ(session.state().currentPlayerId, 10);

    const auto *detective = getPlayer(session.state(), 10);
    ASSERT_NE(detective, nullptr);
    auto detectiveConnections = map.getConnections(detective->position);
    ASSERT_FALSE(detectiveConnections.empty());
    const auto &detectiveMove = detectiveConnections.front();

    EXPECT_TRUE(session.applyMove(10, detectiveMove.via, detectiveMove.destination));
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
    session.start(GameEdition::ORIGINAL);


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
    session.start(GameEdition::ORIGINAL);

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
    session.start(GameEdition::ORIGINAL);
    MapGraph map;
    map.set_GameEdition(GameEdition::ORIGINAL);

    const auto *mrX = getPlayer(session.state(), 11);
    ASSERT_NE(mrX, nullptr);
    const auto *detectivePtr = getPlayer(session.state(), 10);
    ASSERT_NE(detectivePtr, nullptr);

    EXPECT_EQ(session.state().currentPlayerId, 11);
    EXPECT_EQ(session.turnManager().isDoubleMove(), false);

    EXPECT_TRUE(session.doubleMove(11));
    EXPECT_EQ(session.turnManager().isDoubleMove(), true);

    auto firstConnections = map.getConnections(mrX->position);
    ASSERT_FALSE(firstConnections.empty());
    const auto &firstMove = firstConnections.front();

    EXPECT_TRUE(session.applyMove(11, firstMove.via, firstMove.destination));
    EXPECT_EQ(getPlayer(session.state(), 11)->position, firstMove.destination);
    EXPECT_EQ(session.state().currentPlayerId, 11);

    EXPECT_EQ(session.turnManager().isDoubleMove(), false);

    auto secondConnections = map.getConnections(firstMove.destination);
    ASSERT_FALSE(secondConnections.empty());
    const auto &secondMove = secondConnections.front();

    EXPECT_TRUE(session.applyMove(11, secondMove.via, secondMove.destination));
    EXPECT_EQ(getPlayer(session.state(), 11)->position, secondMove.destination);
    EXPECT_EQ(session.state().currentPlayerId, detectivePtr->id);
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
    session.start(GameEdition::ORIGINAL);

    EXPECT_EQ(session.state().currentPlayerId, 11);
    EXPECT_FALSE(session.doubleMove(10));
}

TEST(GameSessionTest, InitializesCorrectly) {
    std::vector<PlayerInfo> players(4);
    players[0].id = 1;
    players[0].name = "A";
    players[1].id = 2;
    players[1].name = "B";
    players[2].id = 3;
    players[2].name = "C";
    players[3].id = 4;
    players[3].name = "D";

    GameSession session(players);
    session.start(GameEdition::ORIGINAL);
    const auto &state = session.state();

    EXPECT_EQ(state.round, 1);
    EXPECT_EQ(state.players.size(), 4);


    int mrXCount = 0;
    int detectiveCount = 0;
    for (const auto &p: state.players) {
        if (p.role == PlayerRole::MisterX)
            mrXCount++;
        if (p.role == PlayerRole::Detective)
            detectiveCount++;
        EXPECT_GT(p.position, 0);
    }
    EXPECT_EQ(mrXCount, 1);
    EXPECT_EQ(detectiveCount, 3);

    const PlayerInfo *currentP = getPlayer(state, state.currentPlayerId);
    ASSERT_NE(currentP, nullptr);
    EXPECT_EQ(currentP->role, PlayerRole::MisterX);
}

TEST(GameSessionTest, ApplyValidMove) {

    std::vector<PlayerInfo> players(2);
    players[0].id = 10;
    players[0].role = PlayerRole::MisterX;
    players[1].id = 20;
    players[1].role = PlayerRole::Detective;

    GameSession session(players);
    session.start(GameEdition::ORIGINAL);
    MapGraph map;
    map.set_GameEdition(GameEdition::ORIGINAL);

    const auto &state = session.state();
    int activeId = state.currentPlayerId;
    const PlayerInfo *activePlayer = getPlayer(state, activeId);
    ASSERT_NE(activePlayer, nullptr);

    int startPos = activePlayer->position;
    int startRound = state.round;


    auto moves = map.getConnections(startPos);
    ASSERT_FALSE(moves.empty()) << "Starting node has no connections!";
    auto move = moves[0];


    bool success = session.applyMove(activeId, move.via, move.destination);
    EXPECT_TRUE(success);


    const auto &newState = session.state();
    const PlayerInfo *pAfter = getPlayer(newState, activeId);

    EXPECT_EQ(pAfter->position, move.destination);
    EXPECT_NE(newState.currentPlayerId, activeId);
    EXPECT_EQ(newState.round, startRound);
}

TEST(GameSessionTest, RejectsInvalidMoves) {
    std::vector<PlayerInfo> players(2);
    players[0].id = 1;
    players[1].id = 2;

    GameSession session(players);
    session.start(GameEdition::ORIGINAL);
    MapGraph map;
    map.set_GameEdition(GameEdition::ORIGINAL);

    const auto &state = session.state();
    int activeId = state.currentPlayerId;
    int inactiveId = (activeId == 1) ? 2 : 1;

    EXPECT_FALSE(session.applyMove(inactiveId, TicketType::Bus, 10));

    const PlayerInfo *activeP = getPlayer(state, activeId);

    int invalidDest = activeP->position;
    EXPECT_FALSE(session.applyMove(activeId, TicketType::Bus, invalidDest));

    auto validMoves = map.getConnections(activeP->position);
    auto hasBusConnection = std::find_if(validMoves.begin(), validMoves.end(),
                                         [](const MapGraph::Connection &conn) { return conn.via == TicketType::Bus; });

    if (hasBusConnection == validMoves.end()) {
        return;
    }
    int validDest = hasBusConnection->destination;
    EXPECT_FALSE(session.applyMove(activeId, TicketType::Intercity, validDest));
}

TEST(GameSessionTest, DoubleMoveSequence) {
    std::vector<PlayerInfo> players(2);
    players[0].id = 1;
    players[0].role = PlayerRole::MisterX;
    players[1].id = 2;
    players[1].role = PlayerRole::Detective;

    GameSession session(players);
    session.start(GameEdition::ORIGINAL);
    MapGraph map;
    map.set_GameEdition(GameEdition::ORIGINAL);

    int mrXId = -1;
    for (auto &p: session.state().players)
        if (p.role == PlayerRole::MisterX)
            mrXId = p.id;
    ASSERT_NE(mrXId, -1);


    EXPECT_TRUE(session.doubleMove(mrXId));


    auto pInfo = getPlayer(session.state(), mrXId);
    auto moves1 = map.getConnections(pInfo->position);
    ASSERT_FALSE(moves1.empty());

    EXPECT_TRUE(session.applyMove(mrXId, moves1[0].via, moves1[0].destination));


    EXPECT_EQ(session.state().currentPlayerId, mrXId);

    pInfo = getPlayer(session.state(), mrXId);
    auto moves2 = map.getConnections(pInfo->position);
    ASSERT_FALSE(moves2.empty());

    EXPECT_TRUE(session.applyMove(mrXId, moves2[0].via, moves2[0].destination));

    EXPECT_NE(session.state().currentPlayerId, mrXId);
}

TEST(GameSessionTest, TravelLogUpdates) {
    std::vector<PlayerInfo> players(2);
    players[0].id = 1;
    players[0].role = PlayerRole::MisterX;
    players[1].id = 2;
    players[1].role = PlayerRole::Detective;

    GameSession session(players);
    session.start(GameEdition::ORIGINAL);
    MapGraph map;
    map.set_GameEdition(GameEdition::ORIGINAL);

    int mrXId = session.state().currentPlayerId;
    const PlayerInfo *pInfo = getPlayer(session.state(), mrXId);
    auto moves = map.getConnections(pInfo->position);

    session.applyMove(mrXId, moves[0].via, moves[0].destination);


    const auto &log = session.state().travelLog;
    ASSERT_EQ(log.entries().size(), 1);
    EXPECT_EQ(log.entries()[0].ticket, moves[0].via);
}


TEST(ChatServiceTest, FormatsAndStoresMessages) {
    std::vector<PlayerInfo> players(2);
    players[0].id = 1;
    players[0].name = "Elia";
    players[1].id = 2;
    players[1].name = "Flurin";

    ChatService chat(&players);

    chat.processMessage(1, "This is an additional test message!");

    const auto &log = chat.messages();
    ASSERT_EQ(log.size(), 1);
    EXPECT_EQ(log[0].senderName, "Elia");
    EXPECT_EQ(log[0].text, "This is an additional test message!");

    chat.processMessage(99, "Who am I?");
    ASSERT_EQ(log.size(), 2);

    EXPECT_FALSE(log[1].text.empty());
}


TEST(PlayerDirectoryTest, RegistryLifecycle) {
    PlayerDirectory directory;

    auto p1 = directory.registerPlayer(100, "Alice", nullptr);
    auto p2 = directory.registerPlayer(101, "Bob", nullptr);

    EXPECT_EQ(directory.size(), 2);
    EXPECT_EQ(p1.name, "Alice");
    EXPECT_EQ(p1.state, PlayerState::Lobby);

    EXPECT_TRUE(directory.updateState(100, PlayerState::Ready));
    auto snapshot = directory.snapshot({100});
    EXPECT_EQ(snapshot[0].state, PlayerState::Ready);

    EXPECT_TRUE(directory.updateRole(100, PlayerRole::Detective));
    snapshot = directory.snapshot({100});
    EXPECT_EQ(snapshot[0].role, PlayerRole::Detective);

    EXPECT_FALSE(directory.updateState(999, PlayerState::InGame));

    auto connections = directory.releaseAllPlayers();
    EXPECT_EQ(connections.size(), 2);
    EXPECT_EQ(directory.size(), 0);
}


TEST(LobbyManagerTest, FacadeOperations) {
    PlayerDirectory directory;
    LobbyManager lobby(directory);

    lobby.registerPlayer(1, "Host", nullptr);
    lobby.registerPlayer(2, "Guest", nullptr);

    auto infos = lobby.snapshotPlayerInfos();
    EXPECT_EQ(infos.size(), 2);

    lobby.setAllPlayersState(PlayerState::InGame);
    auto p1 = lobby.getPlayerInfo(1);
    auto p2 = lobby.getPlayerInfo(2);

    EXPECT_EQ(p1->state, PlayerState::InGame);
    EXPECT_EQ(p2->state, PlayerState::InGame);

    EXPECT_EQ(lobby.socketFor(1), nullptr);
}

TEST(GameSessionTest, DetectivesWinWhenMrXCorneredNoTickets) {
    std::vector<PlayerInfo> players(2);
    players[0].id = 1;
    players[0].role = PlayerRole::MisterX;
    players[1].id = 2;
    players[1].role = PlayerRole::Detective;


    GameSession session(players);
    session.start(GameEdition::ORIGINAL);
    session.updatePlayerPosition(2, 1);
    session.updatePlayerPosition(1, 2);


    int mrXId = 1;

    EXPECT_EQ(session.state().currentPlayerId, mrXId);

    EXPECT_TRUE(session.applyMove(1, TicketType::Bus, 20));
    EXPECT_TRUE(session.applyMove(2, TicketType::S_Bahn, 58));
    EXPECT_TRUE(session.applyMove(1, TicketType::Bus, 2));
    EXPECT_TRUE(session.applyMove(2, TicketType::S_Bahn, 1));
    EXPECT_TRUE(session.applyMove(1, TicketType::Bus, 20));
    EXPECT_TRUE(session.applyMove(2, TicketType::S_Bahn, 58));
    EXPECT_TRUE(session.applyMove(1, TicketType::Generalabonnement, 2));
    EXPECT_TRUE(session.applyMove(2, TicketType::S_Bahn, 1));


    EXPECT_EQ(session.ticketManager().ticketAvailable(mrXId, TicketType::Bus), false);
    EXPECT_EQ(session.ticketManager().ticketAvailable(mrXId, TicketType::S_Bahn), true);
    EXPECT_EQ(session.ticketManager().ticketAvailable(mrXId, TicketType::Intercity), true);
    EXPECT_EQ(session.ticketManager().ticketAvailable(mrXId, TicketType::Halbtax), true);
    EXPECT_EQ(session.ticketManager().ticketAvailable(mrXId, TicketType::Generalabonnement), false);
    EXPECT_EQ(session.state().gameOver, GameOver::Detectives);
}

TEST(GameSessionTest, DetectivesCannotMoveToOccupiedStation) {
    std::vector<PlayerInfo> players(4);
    players[0].id = 1;
    players[0].role = PlayerRole::MisterX;
    players[1].id = 2;
    players[1].role = PlayerRole::Detective;
    players[2].id = 3;
    players[2].role = PlayerRole::Detective;

    GameSession session(players);
    session.start(GameEdition::ORIGINAL);
    MapGraph map;
    map.set_GameEdition(GameEdition::ORIGINAL);
    MapGraph::Connection attemptedMove{};
    int sourceNode = -1;
    for (int node = 1; node <= map.num_nodes; ++node) {
        const auto connections = map.getConnections(node);
        if (!connections.empty()) {
            sourceNode = node;
            attemptedMove = connections.front();
            break;
        }
    }

    ASSERT_NE(sourceNode, -1);
    session.updatePlayerPosition(2, sourceNode);
    session.updatePlayerPosition(3, attemptedMove.destination);

    const auto *mrX = getPlayer(session.state(), 1);
    ASSERT_NE(mrX, nullptr);
    const auto mrXConnections = map.getConnections(mrX->position);
    ASSERT_FALSE(mrXConnections.empty());
    EXPECT_TRUE(session.applyMove(1, mrXConnections.front().via, mrXConnections.front().destination));

    EXPECT_EQ(session.state().currentPlayerId, 2);

    EXPECT_FALSE(session.applyMove(2, attemptedMove.via, attemptedMove.destination));
}


TEST(GameSessionTest, ResourceExhaustionPreventsMove) {
    std::vector<PlayerInfo> players(4);
    players[0].id = 1;
    players[0].role = PlayerRole::MisterX;
    players[1].id = 2;
    players[1].role = PlayerRole::Detective;
    players[2].id = 3;
    players[2].role = PlayerRole::Detective;
    players[3].id = 4;
    players[3].role = PlayerRole::Detective;
    GameSession session(players);
    session.start(GameEdition::ORIGINAL);

    int detId = 2;
    session.updatePlayerPosition(detId, 102);

    session.ticketManager().useTicket(detId, TicketType::Bus, 10);

    EXPECT_FALSE(session.ticketManager().ticketAvailable(detId, TicketType::Bus));

    EXPECT_FALSE(session.applyMove(detId, TicketType::Bus, 103));
}
