#ifndef CHAT_ENTRY_HPP
#define CHAT_ENTRY_HPP

#include <string>

#include <nlohmann/json.hpp>

/**
<<<<<<< HEAD
 * @struct ChatEntry
 * @brief Serializable chat payload mirrored on both client and server.
 *
 * The structure keeps raw identifiers so UIs can decide whether to render names or avatar placeholders.
=======
 * @brief Shared representation of a chat message.
>>>>>>> develop
 */
struct ChatEntry {
    int senderId = -1;
    std::string senderName;
    std::string text;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(ChatEntry, senderId, senderName, text)
};

#endif // CHAT_ENTRY_HPP
