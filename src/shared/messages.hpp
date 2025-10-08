#ifndef MESSAGES_HPP
#define MESSAGES_HPP

#include <iostream>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <utility>
#include <vector>

#include "shared/player_info.hpp"

/**
 * @brief Enumeration of message types used for client/server communication.
 */
enum class MessageType {
    // Server-to-client messages
    WELCOME,
    PLAYER_LIST_UPDATE,
    GAME_START_NOTIFICATION,

    // Client-to-server messages
    SET_NAME,
    ROLE_PREFERENCE,
    READY,
    START_GAME
};

/**
 * @brief Converts MessageType enum to string for JSON serialization.
 */
std::string messageTypeToString(MessageType type);

/**
 * @brief Converts strings to MessageType enum for JSON deserialization.
 */
MessageType stringToMessageType(const std::string &typeStr);

/**
 * @brief Base class for all messages exchanged between client and server.
 */
class Message {
public:
    virtual ~Message() = default;

    virtual MessageType getMessageType() const = 0;
    virtual nlohmann::json toJson() const = 0;

    static std::unique_ptr<Message> fromJson(const nlohmann::json &json);

    template<typename T>
    static std::unique_ptr<T> fromJsonImpl(const nlohmann::json &json) {
        try {
            auto msg = std::make_unique<T>();
            json.get_to(*msg);
            return msg;
        } catch (const std::exception &e) {
            std::cerr << "Failed to deserialize message of type " << typeid(T).name() << ": " << e.what() << std::endl;
            std::abort();
        }
    }

protected:
    static void addMessageType(nlohmann::json &json, MessageType messageType) {
        json["action"] = messageTypeToString(messageType);
    }
};

#define IMPLEMENT_MESSAGE_TOJSON()                                                                                     \
    nlohmann::json toJson() const override {                                                                           \
        nlohmann::json json;                                                                                           \
        addMessageType(json, getMessageType());                                                                        \
        nlohmann::json data = *this;                                                                                   \
        json.update(data);                                                                                             \
        return json;                                                                                                   \
    }

#define IMPLEMENT_EMPTY_MESSAGE_TOJSON()                                                                               \
    nlohmann::json toJson() const override {                                                                           \
        nlohmann::json json;                                                                                           \
        addMessageType(json, getMessageType());                                                                        \
        return json;                                                                                                   \
    }

class SetNameMessage : public Message {
public:
    std::string name;

    explicit SetNameMessage(const std::string &playerName) : name(playerName) {}
    SetNameMessage() = default;

    MessageType getMessageType() const override { return MessageType::SET_NAME; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<SetNameMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<SetNameMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(SetNameMessage, name)
};

class RolePreferenceMessage : public Message {
public:
    PlayerRole role = PlayerRole::None;

    explicit RolePreferenceMessage(PlayerRole prefered_role) : role(prefered_role) {}
    RolePreferenceMessage() = default;

    MessageType getMessageType() const override { return MessageType::ROLE_PREFERENCE; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<RolePreferenceMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<RolePreferenceMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(RolePreferenceMessage, role)
};

class ReadyMessage : public Message {
public:
    ReadyMessage() = default;

    MessageType getMessageType() const override { return MessageType::READY; }
    IMPLEMENT_EMPTY_MESSAGE_TOJSON()

    static std::unique_ptr<ReadyMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<ReadyMessage>(json);
    }

    friend void to_json(nlohmann::json &j, const ReadyMessage &m) { (void) m; }
    friend void from_json(const nlohmann::json &j, ReadyMessage &m) {
        (void) j;
        (void) m;
    }
};

class StartGameMessage : public Message {
public:
    StartGameMessage() = default;

    MessageType getMessageType() const override { return MessageType::START_GAME; }
    IMPLEMENT_EMPTY_MESSAGE_TOJSON()

    static std::unique_ptr<StartGameMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<StartGameMessage>(json);
    }

    friend void to_json(nlohmann::json &j, const StartGameMessage &m) { (void) m; }
    friend void from_json(const nlohmann::json &j, StartGameMessage &m) {
        (void) j;
        (void) m;
    }
};

class PlayerListUpdateMessage : public Message {
public:
    std::vector<PlayerInfo> players;

    explicit PlayerListUpdateMessage(const std::vector<PlayerInfo> &playerList) : players(playerList) {}
    PlayerListUpdateMessage() = default;

    MessageType getMessageType() const override { return MessageType::PLAYER_LIST_UPDATE; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<PlayerListUpdateMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<PlayerListUpdateMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(PlayerListUpdateMessage, players)
};

class GameStartNotificationMessage : public Message {
public:
    std::string announcement;

    explicit GameStartNotificationMessage(std::string message) : announcement(std::move(message)) {}
    GameStartNotificationMessage() = default;

    MessageType getMessageType() const override { return MessageType::GAME_START_NOTIFICATION; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<GameStartNotificationMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<GameStartNotificationMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(GameStartNotificationMessage, announcement)
};

class WelcomeMessage : public Message {
public:
    int playerIndex = -1;

    explicit WelcomeMessage(int index) : playerIndex(index) {}
    WelcomeMessage() = default;

    MessageType getMessageType() const override { return MessageType::WELCOME; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<WelcomeMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<WelcomeMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(WelcomeMessage, playerIndex)
};

#endif // MESSAGES_HPP
