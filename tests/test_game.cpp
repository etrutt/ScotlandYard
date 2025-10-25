#include <gtest/gtest.h>

#include "shared/map_graph.hpp"
#include "shared/player_info.hpp"

TEST(MapGraphTest, AssignsMisterXPosition) {
    MapGraph graph;
    EXPECT_EQ(graph.assign_starting_position(PlayerRole::MisterX), 0);
}

TEST(MapGraphTest, AssignsDetectivePosition) {
    MapGraph graph;
    EXPECT_EQ(graph.assign_starting_position(PlayerRole::Detective), 1);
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
