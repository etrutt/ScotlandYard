#include "shared/ticket_inventory.hpp"

std::ostream &operator<<(std::ostream &os, TicketType type) {
    switch (type) {
        case TicketType::Bus:
            os << "Bus";
            break;
        case TicketType::S_Bahn:
            os << "S_Bahn";
            break;
        case TicketType::Intercity:
            os << "Intercity";
            break;
        case TicketType::Halbtax:
            os << "Halbtax";
            break;
        case TicketType::Generalabonnement:
            os << "GA";
            break;
        default:
            os << "unknown";
            break;
    }
    return os;
}

TicketInventory::TicketInventory() = default;

int TicketInventory::count(TicketType type) const {
    auto it = tickets.find(type);
    if (it == tickets.end()) {
        return 0;
    }
    return it->second;
}

void TicketInventory::set(TicketType type, int amount) { tickets[type] = amount; }

bool TicketInventory::spend(TicketType type, int amount) {
    if (amount <= 0) {
        return true;
    }
    auto it = tickets.find(type);
    if (it == tickets.end() || it->second < amount) {
        return false;
    }
    it->second -= amount;
    return true;
}

void TicketInventory::refund(TicketType type, int amount) {
    if (amount <= 0) {
        return;
    }
    tickets[type] += amount;
}

int &TicketInventory::operator[](TicketType type) { return tickets[type]; }

int TicketInventory::operator[](TicketType type) const { return count(type); }
