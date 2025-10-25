#include "server/chat_service.hpp"

#include <algorithm>

ChatService::ChatService(const std::vector<PlayerInfo> *players) : players_(players) {}

void ChatService::processMessage(int senderId, const std::string &message) {
    (void) senderId;
    (void) message;
}
