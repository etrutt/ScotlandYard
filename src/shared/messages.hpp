#ifndef MESSAGES_HPP
#define MESSAGES_HPP

#include <iostream>
#include <memory>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "shared/chat_entry.hpp"
#include "shared/game_state.hpp"
#include "shared/player_info.hpp"
#include "shared/travel_log.hpp"

/** @file
 *  @brief Message types and payload definitions shared by client and server.
 */

/**
 * @enum MessageType
 * @brief Identifiers for the messages exchanged between client and server.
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
    UPDATE_EDITION,
    HELP,
    // Client-to-server messages
    SET_NAME,
    ROLE_PREFERENCE,
    READY,
    START_GAME,
    SUBMIT_MOVE,
    DOUBLE_MOVE,
    SEND_CHAT,
    SET_EDITION
};
NLOHMANN_JSON_SERIALIZE_ENUM(GameEdition, {
                                                  {GameEdition::SWISS, "SWISS"}, {GameEdition::ORIGINAL, "ORIGINAL"}
                                                  // Map all your enum cases here
                                          })
/**
 * @brief Converts a message type enum into its JSON string representation.
 */
std::string messageTypeToString(MessageType type);

/**
 * @brief Parses a message type enum from its JSON string representation.
 */
std::optional<MessageType> stringToMessageType(const std::string &typeStr);

/**
 * @class Message
 * @brief Base class for all protocol payloads exchanged between client and server.
 *
 * Derived types describe strongly typed data. Each subclass implements getMessageType() so we can include the action
 * discriminator at the top level and reuse nlohmann::json for the rest of the payload.
 */
class Message {
public:
    virtual ~Message() = default;

    virtual MessageType getMessageType() const = 0;
    virtual nlohmann::json toJson() const = 0;

    static std::unique_ptr<Message> fromJson(const nlohmann::json &json);

    /**
     * @brief Helper that instantiates a derived message type and aborts on deserialization failure.
     */
    template<typename T>
    static std::unique_ptr<T> fromJsonImpl(const nlohmann::json &json) {
        try {
            auto msg = std::make_unique<T>();
            json.get_to(*msg);
            return msg;
        } catch (const std::exception &e) {
            std::cerr << "Failed to deserialize message of type " << typeid(T).name() << ": " << e.what() << std::endl;
            return nullptr;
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

/**
 * @class WelcomeMessage
 * @brief Sent by the server after a successful join, carrying the assigned player id.
 */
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

/**
 * @class SetNameMessage
 * @brief Client request to register or update the player's display name.
 */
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

/**
 * @class RolePreferenceMessage
 * @brief Client request to claim a preferred role while still in the lobby.
 */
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

/**
 * @class ReadyMessage
 * @brief Client toggle marking the local player as ready for the match.
 */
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

/**
 * @class PlayerListUpdateMessage
 * @brief Server broadcast containing the current lobby roster and metadata.
 */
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

/**
 * @class StartGameMessage
 * @brief Client request asking the server to transition from lobby to gameplay.
 */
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

/**
 * @class GameStartNotificationMessage
 * @brief Server broadcast announcing that the match has started along with the initial game snapshot.
 */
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

/**
 * @class GameStateUpdateMessage
 * @brief Server broadcast carrying the authoritative game state after each turn.
 */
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

/**
 * @class SubmitMoveMessage
 * @brief Client payload representing a player's proposed move during their turn.
 */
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

/**
 * @class DoubleMoveMessage
 * @brief Client telling server to expect a double move
 */
class DoubleMoveMessage : public Message {
public:
    int player_id;

    DoubleMoveMessage() = default;

    MessageType getMessageType() const override { return MessageType::DOUBLE_MOVE; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<DoubleMoveMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<DoubleMoveMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(DoubleMoveMessage, player_id)
};

/**
 * @class GameEndMessage
 * @brief Server broadcast sent once the session ends, including the winner and travel history.
 */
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

/**
 * @class SendChatMessage
 * @brief Client request to send a chat line to the lobby.
 */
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

/**
 * @class BroadcastChatMessage
 * @brief Server broadcast relaying a chat message to all connected players.
 */
class BroadcastChatMessage : public Message {
public:
    ChatEntry entry;


    BroadcastChatMessage(ChatEntry newEntry) : entry(std::move(newEntry)) {}
    BroadcastChatMessage() = default;

    MessageType getMessageType() const override { return MessageType::BROADCAST_CHAT; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<BroadcastChatMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<BroadcastChatMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(BroadcastChatMessage, entry)
};

/**
 * @class ErrorMessage
 * @brief Server notification carrying a human-readable error string.
 */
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

/**
 * @class UpdateEditionMessage
 * @brief Sent by the server to update clients Game Edition, carrying the chosen Game Edition.
 */
class UpdateEditionMessage : public Message {
public:
    GameEdition selectedGameEdition;

    explicit UpdateEditionMessage(GameEdition newGameEdition) : selectedGameEdition(newGameEdition) {}
    UpdateEditionMessage() = default;

    MessageType getMessageType() const override { return MessageType::UPDATE_EDITION; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<UpdateEditionMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<UpdateEditionMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(UpdateEditionMessage, selectedGameEdition)
};

/**
 * @class SetGameEdtionMessage
 * @brief Client sends selected Game Edition to server.
 */
class SetEditionMessage : public Message {
public:
    GameEdition newGameEdition;

    explicit SetEditionMessage(GameEdition selectedGameEdition) : newGameEdition(selectedGameEdition) {}
    SetEditionMessage() = default;

    MessageType getMessageType() const override { return MessageType::SET_EDITION; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<SetEditionMessage> fromJson(const nlohmann::json &json) {
        return fromJsonImpl<SetEditionMessage>(json);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(SetEditionMessage, newGameEdition)
};

/**
 * @class HelpMessage
 * @brief Server notification carrying a human-readable help message.
 */
class HelpMessage : public Message {
public:
    std::string message;

    explicit HelpMessage(std::string text) : message(std::move(text)) {}
    HelpMessage() = default;

    MessageType getMessageType() const override { return MessageType::HELP; }
    IMPLEMENT_MESSAGE_TOJSON()

    static std::unique_ptr<HelpMessage> fromJson(const nlohmann::json &json) { return fromJsonImpl<HelpMessage>(json); }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(HelpMessage, message)
};


#endif // MESSAGES_HPP
