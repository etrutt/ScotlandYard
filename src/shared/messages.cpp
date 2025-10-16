#include "shared/messages.hpp"

#include <iostream>

std::string messageTypeToString(MessageType type) {
    switch (type) {
        case MessageType::SET_NAME:
            return "set_name";
        case MessageType::ROLE_PREFERENCE:
            return "role_preference";
        case MessageType::READY:
            return "ready";
        case MessageType::START_GAME:
            return "start_game";
        case MessageType::PLAYER_LIST_UPDATE:
            return "update_player_list";
        case MessageType::GAME_START_NOTIFICATION:
            return "game_start_notification";
        case MessageType::WELCOME:
            return "welcome";
    }
    std::cerr << "Unknown MessageType enum value: " << static_cast<int>(type) << std::endl;
    std::abort();
}

MessageType stringToMessageType(const std::string &typeStr) {
    if (typeStr == "set_name")
        return MessageType::SET_NAME;
    if (typeStr == "role_preference")
        return MessageType::ROLE_PREFERENCE;
    if (typeStr == "ready")
        return MessageType::READY;
    if (typeStr == "start_game")
        return MessageType::START_GAME;
    if (typeStr == "update_player_list")
        return MessageType::PLAYER_LIST_UPDATE;
    if (typeStr == "game_start_notification")
        return MessageType::GAME_START_NOTIFICATION;
    if (typeStr == "welcome")
        return MessageType::WELCOME;

    std::cerr << "Unknown message type string: '" << typeStr << "'" << std::endl;
    std::abort();
}

std::unique_ptr<Message> Message::fromJson(const nlohmann::json &json) {
    try {
        if (!json.contains("action")) {
            std::cerr << "Message missing 'action' field: " << json.dump() << std::endl;
            std::abort();
        }

        const std::string actionStr = json.at("action").get<std::string>();
        const MessageType messageType = stringToMessageType(actionStr);

        switch (messageType) {
            case MessageType::SET_NAME:
                return SetNameMessage::fromJson(json);
            case MessageType::ROLE_PREFERENCE:
                return RolePreferenceMessage::fromJson(json);
            case MessageType::READY:
                return ReadyMessage::fromJson(json);
            case MessageType::START_GAME:
                return StartGameMessage::fromJson(json);
            case MessageType::PLAYER_LIST_UPDATE:
                return PlayerListUpdateMessage::fromJson(json);
            case MessageType::GAME_START_NOTIFICATION:
                return GameStartNotificationMessage::fromJson(json);
            case MessageType::WELCOME:
                return WelcomeMessage::fromJson(json);
        }

        std::cerr << "Unhandled message type: " << json.dump() << std::endl;
        std::abort();
    } catch (const std::exception &e) {
        std::cerr << "Error parsing message JSON: " << e.what() << std::endl;
        std::abort();
    }
}
