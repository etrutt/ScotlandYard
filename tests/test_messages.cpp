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

TEST(MessagesTest, WelcomeMessageRoundtrip) {
    WelcomeMessage message(2);

    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *welcome = static_cast<WelcomeMessage *>(parsed.get());

    EXPECT_EQ(2, welcome->player_id);
}

TEST(MessagesTest, RolePreferenceRoundtrip) {
    RolePreferenceMessage message(PlayerRole::MisterX);
    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *rolePreference = static_cast<RolePreferenceMessage *>(parsed.get());

    EXPECT_EQ(rolePreference->role, PlayerRole::MisterX);
}

TEST(MessagesTest, GameStartNotificationMessageRoundtrip) {
    GameState state;
    state.round = 5;
    state.currentPlayerId = 12;
    state.started = true;
    state.isRevealRound = true;
    state.gameOver = GameOver::Detectives;
    // PlayerList, Travellog and TicketInvetories are tested in other messages.

    GameStartNotificationMessage message(state);
    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *gameStart = static_cast<GameStartNotificationMessage *>(parsed.get());

    EXPECT_EQ(gameStart->gameState.round, 5);
    EXPECT_EQ(gameStart->gameState.currentPlayerId, 12);
    EXPECT_EQ(gameStart->gameState.started, true);
    EXPECT_EQ(gameStart->gameState.isRevealRound, true);
    EXPECT_EQ(gameStart->gameState.gameOver, GameOver::Detectives);
}

TEST(MessagesTest, GameStateUpdateMessageRoundtrip) {
    GameState state;
    state.round = 5;
    state.currentPlayerId = 12;
    state.started = true;
    state.isRevealRound = true;
    state.gameOver = GameOver::Detectives;

    GameStateUpdateMessage message(state);
    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *gameStateUpdate = static_cast<GameStateUpdateMessage *>(parsed.get());

    EXPECT_EQ(gameStateUpdate->gameState.round, 5);
    EXPECT_EQ(gameStateUpdate->gameState.currentPlayerId, 12);
    EXPECT_EQ(gameStateUpdate->gameState.started, true);
    EXPECT_EQ(gameStateUpdate->gameState.isRevealRound, true);
    EXPECT_EQ(gameStateUpdate->gameState.gameOver, GameOver::Detectives);
}

TEST(MessagesTest, SubmitMoveMessageRoundtrip) {
    SubmitMoveMessage message;
    message.player_id = 2;
    message.ticket = TicketType::Bus;
    message.destination = 23;

    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *submitMove = static_cast<SubmitMoveMessage *>(parsed.get());

    EXPECT_EQ(submitMove->player_id, 2);
    EXPECT_EQ(submitMove->ticket, TicketType::Bus);
    EXPECT_EQ(submitMove->destination, 23);
}

TEST(MessagesTest, DoubleMoveMessageRoundtrip) {
    DoubleMoveMessage message;
    message.player_id = 2;

    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *doubleMove = static_cast<DoubleMoveMessage *>(parsed.get());

    EXPECT_EQ(doubleMove->player_id, 2);
}

TEST(MessagesTest, GameEndMessageRoundtrip) {
    TravelLog log;
    log.recordMove(1, 2, 23, TicketType::Bus, true);

    GameEndMessage message;
    message.winner = "Elia";
    message.reason = "Passed all tests!";
    message.history = log;
    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *gameEnd = static_cast<GameEndMessage *>(parsed.get());

    EXPECT_EQ(gameEnd->winner, "Elia");
    EXPECT_EQ(gameEnd->reason, "Passed all tests!");
    EXPECT_EQ(gameEnd->history.entries()[0].round, 1);
    EXPECT_EQ(gameEnd->history.entries()[0].playerId, 2);
    EXPECT_EQ(gameEnd->history.entries()[0].ticket, TicketType::Bus);
    EXPECT_EQ(gameEnd->history.entries()[0].destination, 23);
    EXPECT_EQ(gameEnd->history.entries()[0].revealed, true);
}

TEST(MessagesTest, SendChatMessageRoundtrip) {
    SendChatMessage message("This is a test message!");
    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *sendChat = static_cast<SendChatMessage *>(parsed.get());

    EXPECT_EQ(sendChat->message, "This is a test message!");
}

TEST(MessagesTest, BroadcastChatMessageRoundtrip) {
    ChatEntry entry;
    entry.senderId = 2;
    entry.senderName = "Elia";
    entry.text = "This is another test message!";

    BroadcastChatMessage message(entry);
    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *broadcastChat = static_cast<BroadcastChatMessage *>(parsed.get());

    EXPECT_EQ(broadcastChat->entry.senderId, 2);
    EXPECT_EQ(broadcastChat->entry.senderName, "Elia");
    EXPECT_EQ(broadcastChat->entry.text, "This is another test message!");
}

TEST(MessagesTest, ErrorMessageRoundtrip) {
    ErrorMessage message("This is a test error message!");
    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *error = static_cast<ErrorMessage *>(parsed.get());

    EXPECT_EQ(error->message, "This is a test error message!");
}

TEST(MessagesTest, HelpMessageRoundtrip) {
    ErrorMessage message("This is a test help message!");
    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *help = static_cast<HelpMessage *>(parsed.get());

    EXPECT_EQ(help->message, "This is a test help message!");
}

TEST(MessagesTest, SetEditionMessageRoundtrip) {
    GameEdition edition = GameEdition::ORIGINAL;
    SetEditionMessage message(edition);
    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *setEdition = static_cast<SetEditionMessage *>(parsed.get());

    EXPECT_EQ(setEdition->newGameEdition, edition);
}

TEST(MessagesTest, UpdateEditionMessageRoundtrip) {
    GameEdition edition = GameEdition::ORIGINAL;
    UpdateEditionMessage message(edition);
    auto json = message.toJson();
    auto parsed = Message::fromJson(json);
    auto *updateEdition = static_cast<UpdateEditionMessage *>(parsed.get());

    EXPECT_EQ(updateEdition->selectedGameEdition, edition);
}
