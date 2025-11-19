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

    if (auto it = tickets_.find(playerId); it != tickets_.end()) {
        return it->second.count(type) > 0;
    }
    // Player id not found
    return false;
}

bool TicketManager::useTicket(int playerId, TicketType type, int amount) {

    if (!ticketAvailable(playerId, type)) {
        return false;
    }

    if (auto it = tickets_.find(playerId); it != tickets_.end()) {
        return it->second.spend(type, amount);
    }
    // Player id not found
    return false;
}

void TicketManager::grantTicket(int playerId, TicketType type, int amount) {

    if (auto it = tickets_.find(playerId); it != tickets_.end()) {
        it->second.refund(type, amount);
    }
}

TicketInventory TicketManager::getInventory(int playerId) const { return tickets_.at(playerId); }
