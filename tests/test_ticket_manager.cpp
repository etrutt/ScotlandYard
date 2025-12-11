#include <gtest/gtest.h>

#include <vector>

#include "server/ticket_manager.hpp"
#include "shared/game_state.hpp"
#include "shared/map_graph.hpp"
#include "shared/player_info.hpp"
#include "shared/ticket_inventory.hpp"


TEST(TicketManagerTest, CorrectlyIntitializeThreeDetectives) {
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
TEST(TicketManagerTest, CorrectlyIntitializeTwoDetectives) {
    std::vector<PlayerInfo> players(3);
    players[0].id = 1;
    players[0].role = PlayerRole::Detective;
    players[1].id = 2;
    players[1].role = PlayerRole::MisterX;
    players[2].id = 3;
    players[2].role = PlayerRole::Detective;

    TicketManager manager(players);

    EXPECT_EQ(manager.getInventory(2).count(TicketType::Halbtax), 2);
    EXPECT_EQ(manager.getInventory(2).count(TicketType::Generalabonnement), 2);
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

TEST(TicketManagerTest, UseTicketMechanics) {
    std::vector<PlayerInfo> players(1);
    players[0].id = 10;
    players[0].role = PlayerRole::Detective;

    TicketManager manager(players);

    EXPECT_TRUE(manager.ticketAvailable(10, TicketType::Bus));
    EXPECT_EQ(manager.getInventory(10).count(TicketType::Bus), 10);

    bool success = manager.useTicket(10, TicketType::Bus, 1);
    EXPECT_TRUE(success);
    EXPECT_EQ(manager.getInventory(10).count(TicketType::Bus), 9);

    EXPECT_FALSE(manager.ticketAvailable(10, TicketType::Halbtax));
    success = manager.useTicket(10, TicketType::Halbtax, 1);
    EXPECT_FALSE(success);
}

TEST(TicketManagerTest, GrantTicketMechanics) {
    std::vector<PlayerInfo> players(1);
    players[0].id = 10;
    players[0].role = PlayerRole::MisterX;

    TicketManager manager(players);

    EXPECT_EQ(manager.getInventory(10).count(TicketType::Bus), 3);

    manager.grantTicket(10, TicketType::Bus, 1);
    EXPECT_EQ(manager.getInventory(10).count(TicketType::Bus), 4);

    manager.grantTicket(10, TicketType::Bus, 5);
    EXPECT_EQ(manager.getInventory(10).count(TicketType::Bus), 9);
}

TEST(TicketManagerTest, HandlesInvalidPlayers) {
    std::vector<PlayerInfo> players(1);
    players[0].id = 1;
    players[0].role = PlayerRole::Detective;
    TicketManager manager(players);


    EXPECT_FALSE(manager.ticketAvailable(99, TicketType::Bus));
    EXPECT_FALSE(manager.useTicket(99, TicketType::Bus, 1));


    EXPECT_NO_THROW(manager.grantTicket(99, TicketType::Bus, 1));


    EXPECT_THROW(manager.getInventory(99), std::out_of_range);
}

TEST(TicketManagerTest, DepletesTicketsFully) {
    std::vector<PlayerInfo> players(1);
    players[0].id = 1;
    players[0].role = PlayerRole::Detective;

    TicketManager manager(players);


    EXPECT_TRUE(manager.useTicket(1, TicketType::Intercity, 4));
    EXPECT_EQ(manager.getInventory(1).count(TicketType::Intercity), 0);
    EXPECT_FALSE(manager.ticketAvailable(1, TicketType::Intercity));


    EXPECT_FALSE(manager.useTicket(1, TicketType::Intercity, 1));
}
