#ifndef CHAT_ENTRY_HPP
#define CHAT_ENTRY_HPP

#include <string>

#include <nlohmann/json.hpp>

/**
 * @struct ChatEntry
 * @brief Serializable chat payload mirrored on both client and server.
 *
 * The structure keeps raw identifiers so UIs can decide whether to render names or avatar placeholders.
 */
struct ChatEntry {
    int senderId = -1;
    std::string senderName;
    std::string text;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(ChatEntry, senderId, senderName, text)
};

#endif // CHAT_ENTRY_HPP
