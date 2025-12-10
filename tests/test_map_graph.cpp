#include <gtest/gtest.h>

#include "shared/game_state.hpp"
#include "shared/map_graph.hpp"
#include "shared/player_info.hpp"
#include "shared/ticket_inventory.hpp"

TEST(MapGraphTest, AssignsMisterXPosition) {
    GameEdition edition = GameEdition::ORIGINAL;
    MapGraph graph;
    graph.set_GameEdition(edition);
    int idx = 0;
    EXPECT_EQ(graph.assign_starting_position(PlayerRole::MisterX, idx), 82);
}

TEST(MapGraphTest, AssignsDetectivePosition) {
    GameEdition edition = GameEdition::ORIGINAL;
    MapGraph graph;
    graph.set_GameEdition(edition);
    int idx = 0;
    EXPECT_EQ(graph.assign_starting_position(PlayerRole::Detective, idx), 41);
}

TEST(MapGraphTest, ContainsExpectedConnections) {
    GameEdition edition = GameEdition::ORIGINAL;
    MapGraph graph;
    graph.set_GameEdition(edition);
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
    GameEdition edition = GameEdition::ORIGINAL;
    MapGraph graph;
    graph.set_GameEdition(edition);
    EXPECT_TRUE(graph.getConnections(-5).empty());
    EXPECT_TRUE(graph.getConnections(9999).empty());
}
