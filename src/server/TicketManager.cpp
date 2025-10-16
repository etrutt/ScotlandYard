#include "server/TicketManager.hpp"

TicketManager::TicketManager(const std::vector<PlayerInfo> &players) {
    for (const auto &player: players) {
        TicketInventory inventory;

        switch (player.role) {
            case PlayerRole::MisterX:
                inventory[TicketType::Bus] = 3;
                inventory[TicketType::S_Bahn] = 3;
                inventory[TicketType::Intercity] = 2;
                inventory[TicketType::Halbtax] = 1;
                inventory[TicketType::Generalabonnement] = 1;
                break;
            case PlayerRole::Detective:
                inventory[TicketType::Bus] = 10;
                inventory[TicketType::S_Bahn] = 8;
                inventory[TicketType::Intercity] = 4;
                inventory[TicketType::Halbtax] = 0;
                inventory[TicketType::Generalabonnement] = 0;
                break;
            case PlayerRole::None:
                break;
        }

        tickets_.emplace(player.id, std::move(inventory));
    }
}

bool TicketManager::available(int playerId, TicketType type) const { return tickets_.at(playerId)[type] > 0; }


void TicketManager::consume(int playerId, TicketType type) {
    (void) playerId;
    (void) type;
    // TODO implement ticket usage
}
