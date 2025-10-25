#ifndef MESSAGES_HPP
#define MESSAGES_HPP

#include <iostream>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <utility>
#include <vector>

#include "shared/game_state.hpp"
#include "shared/player_info.hpp"
#include "shared/travel_log.hpp"

/**
 * @brief Enumeration of message types used for client/server communication.
 */
enum class MessageType {
    // Server-to-client messages
    WELCOME,
    PLAYER_LIST_UPDATE,
    GAME_START_NOTIFICATION,
    GAME_STATE_UPDATE,
    GAME_END,
    BROADCAST_CHAT,
    ERROR,

    // Client-to-server messages
    SET_NAME,
    ROLE_PREFERENCE,
    READY,
    START_GAME,
    SUBMIT_MOVE,
    SEND_CHAT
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

class WelcomeMessage : public Message {
public:
    int player_id;

    explicit WelcomeMessage(int id) : player_id(id) {}
    WelcomeMessage() = default;

    MessageType getMessageType() const override { return MessageType::WELCOME; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<WelcomeMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<WelcomeMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(WelcomeMessage, player_id)
};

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

class GameStartNotificationMessage : public Message {
public:
    GameState gameState;

    explicit GameStartNotificationMessage(GameState state) : gameState(std::move(state)) {}
    GameStartNotificationMessage() = default;

    MessageType getMessageType() const override { return MessageType::GAME_START_NOTIFICATION; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<GameStartNotificationMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<GameStartNotificationMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(GameStartNotificationMessage, gameState)
};

class GameStateUpdateMessage : public Message {
public:
    GameState gameState;

    explicit GameStateUpdateMessage(GameState state) : gameState(std::move(state)) {}
    GameStateUpdateMessage() = default;

    MessageType getMessageType() const override { return MessageType::GAME_STATE_UPDATE; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<GameStateUpdateMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<GameStateUpdateMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(GameStateUpdateMessage, gameState)
};

class SubmitMoveMessage : public Message {
public:
    int player_id;
    TicketType ticket;
    int destination;

    SubmitMoveMessage() = default;

    MessageType getMessageType() const override { return MessageType::SUBMIT_MOVE; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<SubmitMoveMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<SubmitMoveMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(SubmitMoveMessage, player_id, ticket, destination)
};

class GameEndMessage : public Message {
public:
    std::string winner;
    std::string reason;
    TravelLog history;

    GameEndMessage() = default;

    MessageType getMessageType() const override { return MessageType::GAME_END; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<GameEndMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<GameEndMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(GameEndMessage, winner, reason, history)
};

class SendChatMessage : public Message {
public:
    std::string message;

    explicit SendChatMessage(std::string text) : message(std::move(text)) {}
    SendChatMessage() = default;

    MessageType getMessageType() const override { return MessageType::SEND_CHAT; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<SendChatMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<SendChatMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(SendChatMessage, message)
};

class BroadcastChatMessage : public Message {
public:
    int sender_id;
    std::string message;

    BroadcastChatMessage(int id, std::string text) : sender_id(id), message(std::move(text)) {}
    BroadcastChatMessage() = default;

    MessageType getMessageType() const override { return MessageType::BROADCAST_CHAT; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<BroadcastChatMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<BroadcastChatMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(BroadcastChatMessage, sender_id, message)
};

class ErrorMessage : public Message {
public:
    std::string message;

    explicit ErrorMessage(std::string text) : message(std::move(text)) {}
    ErrorMessage() = default;

    MessageType getMessageType() const override { return MessageType::ERROR; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<ErrorMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<ErrorMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(ErrorMessage, message)
};

#endif // MESSAGES_HPP
