
#ifndef CHATSERVICE_HPP
#define CHATSERVICE_HPP

#include <string>
#include <vector>

#include "shared/chat_entry.hpp"
#include "shared/player_info.hpp"

/**
 * @class ChatService
 * @brief Lightweight hub that routes chat messages through the server.
 */

std::ostream &operator<<(std::ostream &os, ChatEntry entry);

class ChatService {
public:
    /**
     * @brief Constructor
     * @param players Snapshot of all the players in the game
     */
    explicit ChatService(const std::vector<PlayerInfo> *players = nullptr);

    /**
     * @brief Saves message and prepares for broadcast to other players
     */
    void processMessage(int senderId, const std::string &message);

    /**
     * @brief Returns the immutable messages for broadcasting.
     */
    const std::vector<ChatEntry> &messages() const { return messages_; }

private:
    const std::vector<PlayerInfo> *players_ = nullptr;
    std::vector<ChatEntry> messages_;
};

#endif // CHATSERVICE_HPP
