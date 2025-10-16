#include <gtest/gtest.h>

#include "shared/messages.hpp"

TEST(MessagesTest, SetNameRoundtrip) {
    SetNameMessage message("Tester");
    auto json = message.toJson();

    auto parsed = Message::fromJson(json);
    auto *setName = static_cast<SetNameMessage *>(parsed.get());

    EXPECT_EQ(setName->name, "Tester");
}

TEST(MessagesTest, PlayerListUpdateRoundtrip) {
    std::vector<PlayerInfo> players = {
            {0, "Alice", PlayerState::Ready, PlayerRole::Detective},
            {1, "Bob", PlayerState::Lobby, PlayerRole::MisterX},
    };
    PlayerListUpdateMessage update(players);

    auto json = update.toJson();
    auto parsed = Message::fromJson(json);
    auto *list = static_cast<PlayerListUpdateMessage *>(parsed.get());

    ASSERT_EQ(list->players.size(), players.size());
    EXPECT_EQ(list->players[0].id, 0);
    EXPECT_EQ(list->players[0].name, "Alice");
    EXPECT_EQ(list->players[0].state, PlayerState::Ready);
    EXPECT_EQ(list->players[0].role, PlayerRole::Detective);
}

TEST(MessagesTest, GameStartNotificationRoundtrip) {
    GameStartNotificationMessage message("Game started.");
    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *start = static_cast<GameStartNotificationMessage *>(parsed.get());

    EXPECT_EQ(start->announcement, "Game started.");
}

TEST(MessagesTest, RolePreferenceRoundtrip) {
    RolePreferenceMessage message(PlayerRole::MisterX);
    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *rolePreference = static_cast<RolePreferenceMessage *>(parsed.get());

    EXPECT_EQ(rolePreference->role, PlayerRole::MisterX);
}
