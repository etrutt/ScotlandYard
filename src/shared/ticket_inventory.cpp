#include "shared/ticket_inventory.hpp"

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
