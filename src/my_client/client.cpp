#include "client.hpp"

#include <sockpp/tcp_connector.h>
#include <functional>
#include <iostream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <thread>
#include <sys/socket.h>

#include "shared/messages.hpp"

Client::Client(const std::string &serverAddress, int port, std::string playerName) : running(true) {
    connection = sockpp::tcp_connector({serverAddress, static_cast<in_port_t>(port)});
    if (!connection) {
        throw std::runtime_error("Failed to connect to the server");
    }

    // Welcome message logic
    char buf[1024];
    ssize_t n = connection.read(buf, sizeof(buf));
    if (n > 0) {
        std::string message(buf, n);
        nlohmann::json welcomeJson = nlohmann::json::parse(message);
        auto welcomeMessage = Message::fromJson(welcomeJson);
        auto *welcome = static_cast<WelcomeMessage *>(welcomeMessage.get());
        playerId = welcome->player_id;
    }

    listenerThread = std::thread(&Client::listenForServerMessages, this);
    sendName(playerName);
}

Client::~Client() {
    running = false;

    // --- THE CORRECT FIX ---
    // Use handle() to get the file descriptor
    if (connection) {
        shutdown(connection.handle(), SHUT_RD);
    }
    // -----------------------

    if (listenerThread.joinable()) {
        listenerThread.join();
    }

    connection.close();
}

void Client::listenForServerMessages() {
    char buf[4096];
    while (running) {
        try {
            ssize_t n = connection.read(buf, sizeof(buf));
            if (n <= 0) {
                // Server disconnected or we shut down
                if (running) {
                    running = false;
                    notifyUpdate(""); // Notify UI of disconnect
                }
                break;
            }

            std::string message(buf, n);
            nlohmann::json receivedJson = nlohmann::json::parse(message);
            handleServerMessage(receivedJson);
        } catch (const std::exception &ex) {
            if (running) { // Only log error if we weren't trying to shut down
                std::cerr << "Exception in ServerListener: " << ex.what() << std::endl;
            }
            break;
        }
    }
}

void Client::handleServerMessage(const nlohmann::json &message) {
    try {
        auto parsedMessage = Message::fromJson(message);
        MessageType messageType = parsedMessage->getMessageType();

        switch (messageType) {
            case MessageType::PLAYER_LIST_UPDATE: {
                auto *playerListMessage = static_cast<PlayerListUpdateMessage *>(parsedMessage.get());
                {
                    std::lock_guard<std::mutex> lock(playerListMutex_);
                    playerList_ = playerListMessage->players;
                }
                notifyUpdate(message.dump());
                break;
            }
            // ... handle other message types
            default:
                notifyUpdate(message.dump());
                break;
        }
    } catch (const std::exception &ex) {
        std::cerr << "Error handling server message: " << ex.what() << std::endl;
    }
}

void Client::notifyUpdate(const std::string &message) {
    std::lock_guard<std::mutex> lock(callbackMutex_);
    if (updateCallback) {
        updateCallback(message);
    } else {
        pendingMessage = message;
    }
}

std::vector<PlayerInfo> Client::getPlayerList() const {
    std::lock_guard<std::mutex> lock(playerListMutex_);
    return playerList_;
}

bool Client::areAllPlayersReady() const {
    std::lock_guard<std::mutex> lock(playerListMutex_);
    if (playerList_.size() < 2 || playerList_.size() > 6) {
        return false;
    }
    for (const auto &player: playerList_) {
        if (player.state != PlayerState::Ready) {
            return false;
        }
    }
    return !playerList_.empty();
}

void Client::sendAction(nlohmann::json &actionJson) {
    std::string message = actionJson.dump();
    if (connection.write(message) != message.size()) {
        // You could throw, or you could set running = false and notify
        std::cerr << "Failed to send action to server" << std::endl;
        running = false;
    }
}

void Client::setUpdateCallback(std::function<void(const std::string &)> callback) {
    std::lock_guard<std::mutex> lock(callbackMutex_);
    updateCallback = callback;

    if (!pendingMessage.empty() && updateCallback) {
        updateCallback(pendingMessage);
        pendingMessage.clear();
    }
}

void Client::clearUpdateCallback() {
    std::lock_guard<std::mutex> lock(callbackMutex_);
    updateCallback = nullptr;
}

void Client::sendName(const std::string &name) {
    SetNameMessage message(name);
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

int Client::getPlayerId() const { return playerId; }

void Client::toggleReady() {
    ReadyMessage message;
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}

void Client::sendStartGame() {
    StartGameMessage message;
    nlohmann::json actionJson = message.toJson();
    sendAction(actionJson);
}


// ... other send functions





// #include "client.hpp"

// #include <sockpp/tcp_connector.h>

// #include <functional>
// #include <iostream>
// #include <nlohmann/json.hpp>
// #include <stdexcept>
// #include <thread>

// #include "shared/messages.hpp"

// Client::Client(const std::string &serverAddress, int port, std::string playerName) : running(true) {
//     connection = sockpp::tcp_connector({serverAddress, static_cast<in_port_t>(port)});
//     if (!connection) {
//         throw std::runtime_error("Failed to connect to the server");
//     }

//     char buf[1024];
//     ssize_t n = connection.read(buf, sizeof(buf));
//     if (n > 0) {
//         std::string message(buf, n);
//         nlohmann::json welcomeJson = nlohmann::json::parse(message);
//         auto welcomeMessage = Message::fromJson(welcomeJson);
//         auto *welcome = static_cast<WelcomeMessage *>(welcomeMessage.get());
//         playerId = welcome->player_id;
//     }

//     listenerThread = std::thread(&Client::listenForServerMessages, this);

//     sendName(playerName);
// }

// Client::~Client() {
//     running = false;

//     if (listenerThread.joinable()) {
//         listenerThread.join();
//     }
//     connection.close();

// }

// void Client::listenForServerMessages() {
//     char buf[4096];
//     while (running) {
//         try {
//             ssize_t n = connection.read(buf, sizeof(buf));
//             if (n <= 0) {
//                 if (running) { // Check if we shut down on purpose
//                     notifyUpdate("");
//                 }
//                 break;
//             }

//             std::string message(buf, n);
//             nlohmann::json receivedJson = nlohmann::json::parse(message);
//             handleServerMessage(receivedJson);
//         } catch (const std::exception &ex) {
//             std::cerr << "Exception in ServerListener: " << ex.what() << std::endl;
//             break;
//         }
//     }

//     running = false;
// }

// void Client::handleServerMessage(const nlohmann::json &message) {
//     try {
//         auto parsedMessage = Message::fromJson(message);
//         MessageType messageType = parsedMessage->getMessageType();

//         switch (messageType) {
//             case MessageType::PLAYER_LIST_UPDATE: {
//                 auto *playerListMessage = static_cast<PlayerListUpdateMessage *>(parsedMessage.get());
//                 {
//                 std::lock_guard<std::mutex> lock(playerListMutex_);
//                 playerList_ = playerListMessage->players;
//                 }
//                 //playerList_ = playerListMessage->players;
//                 notifyUpdate(message.dump());
//                 break;
//             }
//             case MessageType::GAME_START_NOTIFICATION: {
//                 auto *state = static_cast<GameStartNotificationMessage *>(parsedMessage.get());
//                 std::cout << message.dump() << std::endl;
//                 notifyUpdate(message.dump());
//                 break;
//             }
//             case MessageType::GAME_STATE_UPDATE:
//             case MessageType::GAME_END:
//             case MessageType::BROADCAST_CHAT:
//                 notifyUpdate(message.dump());
//                 break;
//             case MessageType::WELCOME: {
//                 auto *welcome = static_cast<WelcomeMessage *>(parsedMessage.get());
//                 playerId = welcome->player_id;
//                 notifyUpdate(message.dump());
//                 break;
//             }
//             case MessageType::ERROR:
//                 notifyUpdate(message.dump());
//                 break;
//             default:
//                 std::cerr << "Unexpected message type from server: " << static_cast<int>(messageType) << std::endl;
//                 break;
//         }
//     } catch (const std::exception &ex) {
//         std::cerr << "Error handling server message: " << ex.what() << std::endl;
//     }
// }

// void Client::notifyUpdate(const std::string &message) {
//     std::lock_guard<std::mutex> lock(callbackMutex_);
//     if (updateCallback) {
//         updateCallback(message);
//     } else {
//         pendingMessage = message;
//     }
// }

// std::vector<PlayerInfo> Client::getPlayerList() const {
//     std::lock_guard<std::mutex> lock(playerListMutex_);
//     return playerList_;
// }


// bool Client::areAllPlayersReady() const {
//     std::lock_guard<std::mutex> lock(playerListMutex_);

//     // The rest of your function is fine
//     if (playerList_.size() < 2 || playerList_.size() > 6) {
//         return false;
//     }
//     for (const auto &player: playerList_) {
//         if (player.state != PlayerState::Ready) {
//             return false;
//         }
//     }
//     return !playerList_.empty();
// }


// void Client::sendAction(nlohmann::json &actionJson) {
//     std::string message = actionJson.dump();
//     if (connection.write(message) != message.size()) {
//         throw std::runtime_error("Failed to send action to server");
//     }
// }

// void Client::setUpdateCallback(std::function<void(const std::string &)> callback) {
//     std::lock_guard<std::mutex> lock(callbackMutex_);
//     updateCallback = callback;

//     if (!pendingMessage.empty() && updateCallback) {
//         updateCallback(pendingMessage);
//         pendingMessage.clear();
//     }
// }

// void Client::clearUpdateCallback() { // <-- ADD THIS WHOLE FUNCTION
//     std::lock_guard<std::mutex> lock(callbackMutex_);
//     updateCallback = nullptr;
// }

// void Client::sendName(const std::string &name) {
//     SetNameMessage message(name);
//     nlohmann::json actionJson = message.toJson();
//     sendAction(actionJson);
// }

// int Client::getPlayerId() const { return playerId; }

// void Client::sendRolePreference(PlayerRole selectedRole) {
//     RolePreferenceMessage message(selectedRole);
//     nlohmann::json actionJson = message.toJson();
//     sendAction(actionJson);
// }

// void Client::toggleReady() {
//     ReadyMessage message;
//     nlohmann::json actionJson = message.toJson();
//     sendAction(actionJson);
// }

// void Client::sendStartGame() {
//     StartGameMessage message;
//     nlohmann::json actionJson = message.toJson();
//     sendAction(actionJson);
// }

// void Client::sendChat(const std::string &text) {
//     SendChatMessage message(text);
//     nlohmann::json actionJson = message.toJson();
//     sendAction(actionJson);
// }

// void Client::submitMove(TicketType ticket, int destination) {
//     SubmitMoveMessage message;
//     message.player_id = playerId;
//     message.ticket = ticket;
//     message.destination = destination;
//     nlohmann::json actionJson = message.toJson();
//     sendAction(actionJson);
// }
