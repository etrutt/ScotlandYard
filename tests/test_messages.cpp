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
    std::vector<PlayerInfo> players = {{"Alice", true}, {"Bob", false}};
    PlayerListUpdateMessage update(players);

    auto json = update.toJson();
    auto parsed = Message::fromJson(json);
    auto *list = static_cast<PlayerListUpdateMessage *>(parsed.get());

    ASSERT_EQ(list->players.size(), players.size());
    EXPECT_EQ(list->players[0].name, "Alice");
    EXPECT_TRUE(list->players[0].ready);
}

TEST(MessagesTest, GameStartNotificationRoundtrip) {
    GameStartNotificationMessage message("Game started.");
    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *start = static_cast<GameStartNotificationMessage *>(parsed.get());

    EXPECT_EQ(start->announcement, "Game started.");
}
