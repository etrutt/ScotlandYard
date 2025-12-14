#include "shared/messages.hpp"

#include <iostream>

std::string messageTypeToString(MessageType type) {
    switch (type) {
        // Server-to-client
        case MessageType::WELCOME:
            return "welcome";
        case MessageType::PLAYER_LIST_UPDATE:
            return "update_player_list";
        case MessageType::GAME_START_NOTIFICATION:
            return "start_game";
        case MessageType::GAME_STATE_UPDATE:
            return "update_game_state";
        case MessageType::GAME_END:
            return "game_end";
        case MessageType::BROADCAST_CHAT:
            return "receive_chat";
        case MessageType::ERROR:
            return "error";
        case MessageType::UPDATE_EDITION:
            return "update_edition";
        case MessageType::HELP:
            return "help";

        // Client-to-server
        case MessageType::SET_NAME:
            return "set_name";
        case MessageType::ROLE_PREFERENCE:
            return "role_preference";
        case MessageType::READY:
            return "ready";
        case MessageType::START_GAME:
            return "request_game_start";
        case MessageType::SUBMIT_MOVE:
            return "submit_move";
        case MessageType::DOUBLE_MOVE:
            return "double_move";
        case MessageType::SEND_CHAT:
            return "send_chat";
        case MessageType::SET_EDITION:
            return "set_edition";
    }
    std::cerr << "Unknown MessageType enum value: " << static_cast<int>(type) << std::endl;
    return "unknown";
}

std::optional<MessageType> stringToMessageType(const std::string &typeStr) {
    // Server-to-client
    if (typeStr == "welcome")
        return MessageType::WELCOME;
    if (typeStr == "update_player_list")
        return MessageType::PLAYER_LIST_UPDATE;
    if (typeStr == "start_game")
        return MessageType::GAME_START_NOTIFICATION;
    if (typeStr == "update_game_state")
        return MessageType::GAME_STATE_UPDATE;
    if (typeStr == "game_end")
        return MessageType::GAME_END;
    if (typeStr == "receive_chat")
        return MessageType::BROADCAST_CHAT;
    if (typeStr == "error")
        return MessageType::ERROR;
    if (typeStr == "update_edition")
        return MessageType::UPDATE_EDITION;
    if (typeStr == "help")
        return MessageType::HELP;


    // Client-to-server
    if (typeStr == "set_name")
        return MessageType::SET_NAME;
    if (typeStr == "role_preference")
        return MessageType::ROLE_PREFERENCE;
    if (typeStr == "ready")
        return MessageType::READY;
    if (typeStr == "request_game_start")
        return MessageType::START_GAME;
    if (typeStr == "submit_move")
        return MessageType::SUBMIT_MOVE;
    if (typeStr == "double_move")
        return MessageType::DOUBLE_MOVE;
    if (typeStr == "send_chat")
        return MessageType::SEND_CHAT;
    if (typeStr == "set_edition")
        return MessageType::SET_EDITION;

    return std::nullopt;
}

std::unique_ptr<Message> Message::fromJson(const nlohmann::json &json) {
    try {
        if (!json.contains("action")) {
            std::cerr << "Message missing 'action' field: " << json.dump() << std::endl;
            return nullptr;
        }

        const std::string actionStr = json.at("action").get<std::string>();
        const auto messageTypeOpt = stringToMessageType(actionStr);
        if (!messageTypeOpt.has_value()) {
            std::cerr << "Unknown message type string: '" << actionStr << "'" << std::endl;
            return nullptr;
        }
        const MessageType messageType = *messageTypeOpt;

        switch (messageType) {
            // Server-to-client
            case MessageType::WELCOME:
                return WelcomeMessage::fromJson(json);
            case MessageType::PLAYER_LIST_UPDATE:
                return PlayerListUpdateMessage::fromJson(json);
            case MessageType::GAME_START_NOTIFICATION:
                return GameStartNotificationMessage::fromJson(json);
            case MessageType::GAME_STATE_UPDATE:
                return GameStateUpdateMessage::fromJson(json);
            case MessageType::GAME_END:
                return GameEndMessage::fromJson(json);
            case MessageType::BROADCAST_CHAT:
                return BroadcastChatMessage::fromJson(json);
            case MessageType::ERROR:
                return ErrorMessage::fromJson(json);
            case MessageType::UPDATE_EDITION:
                return UpdateEditionMessage::fromJson(json);
            case MessageType::HELP:
                return HelpMessage::fromJson(json);


            // Client-to-server
            case MessageType::SET_NAME:
                return SetNameMessage::fromJson(json);
            case MessageType::ROLE_PREFERENCE:
                return RolePreferenceMessage::fromJson(json);
            case MessageType::READY:
                return ReadyMessage::fromJson(json);
            case MessageType::START_GAME:
                return StartGameMessage::fromJson(json);
            case MessageType::SUBMIT_MOVE:
                return SubmitMoveMessage::fromJson(json);
            case MessageType::DOUBLE_MOVE:
                return DoubleMoveMessage::fromJson(json);
            case MessageType::SEND_CHAT:
                return SendChatMessage::fromJson(json);
            case MessageType::SET_EDITION:
                return SetEditionMessage::fromJson(json);
        }

        std::cerr << "Unhandled message type: " << json.dump() << std::endl;
        return nullptr;
    } catch (const std::exception &e) {
        std::cerr << "Error parsing message JSON: " << e.what() << std::endl;
        return nullptr;
    }
}
