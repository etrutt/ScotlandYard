#include "server/ticket_manager.hpp"

TicketManager::TicketManager(const std::vector<PlayerInfo> &players) {
    const int num_detectives = players.size() - 1;
    for (const auto &player: players) {
        TicketInventory inventory;

        switch (player.role) {
            case PlayerRole::MisterX:
                inventory.set(TicketType::Bus, 3);
                inventory.set(TicketType::S_Bahn, 3);
                inventory.set(TicketType::Intercity, 2);
                inventory.set(TicketType::Halbtax, num_detectives);
                inventory.set(TicketType::Generalabonnement, num_detectives);
                break;
            case PlayerRole::Detective:
                inventory.set(TicketType::Bus, 10);
                inventory.set(TicketType::S_Bahn, 8);
                inventory.set(TicketType::Intercity, 4);
                inventory.set(TicketType::Halbtax, 0);
                inventory.set(TicketType::Generalabonnement, 0);
                break;
            case PlayerRole::None:
                break;
        }

        tickets_.emplace(player.id, std::move(inventory));
    }
}

bool TicketManager::ticketAvailable(int playerId, TicketType type) const {
    (void) playerId;
    (void) type;
    return false;
}

bool TicketManager::useTicket(int playerId, TicketType type, int amount) {
    (void) playerId;
    (void) type;
    (void) amount;
    return false;
}

void TicketManager::grantTicket(int playerId, TicketType type, int amount) {
    (void) playerId;
    (void) type;
    (void) amount;
}

TicketInventory TicketManager::getInventory(int playerId) const {
    (void) playerId;
    return TicketInventory{};
}
