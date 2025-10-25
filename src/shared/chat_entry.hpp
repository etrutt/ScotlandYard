#ifndef CHAT_ENTRY_HPP
#define CHAT_ENTRY_HPP

#include <string>

#include <nlohmann/json.hpp>

/**
 * @brief Shared representation of a chat message.
 */
struct ChatEntry {
    int senderId = -1;
    std::string senderName;
    std::string text;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(ChatEntry, senderId, senderName, text)
};

#endif // CHAT_ENTRY_HPP
