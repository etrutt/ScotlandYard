#include "server/chat_service.hpp"

#include <algorithm>
#include <iostream>

std::ostream &operator<<(std::ostream &os, ChatEntry entry) {
    os << "Sender ID = " << entry.senderId << " Sender Name = " << entry.senderName << " Message: " << entry.text;
    return os;
}

ChatService::ChatService(const std::vector<PlayerInfo> *players) : players_(players) {}


void ChatService::processMessage(int senderId, const std::string &message) {
    if (!players_) {
        // No players are here yet.
        return;
    }

    std::string senderName = "Unknown";
    auto it = std::find_if(players_->begin(), players_->end(),
                           [senderId](const PlayerInfo &p) { return p.id == senderId; });

    if (it != players_->end()) {
        senderName = it->name;
    }

    ChatEntry entry;
    entry.senderId = senderId;
    entry.senderName = senderName;
    entry.text = message;

    messages_.push_back(std::move(entry));
}
