#include "client/lobby_frame.hpp"
#include <nlohmann/json.hpp>

LobbyFrame::LobbyFrame(Client* client, const std::string& playerName)
    : client_(client), playerName_(playerName) {

    // Set a callback, but it no longer needs to update the player list
    // (since render() gets it from the client directly).
    // You can use this for other messages (like "Game Starting").
    client_->setUpdateCallback([this](const std::string& message) {
        if (message.empty()) return;
        try {
            auto jsonMsg = nlohmann::json::parse(message);
            // ... handle other message types if needed
        } catch (...) {
            // ignore invalid messages
        }
    });
}

LobbyFrame::~LobbyFrame() {
    if (client_) {
        client_->clearUpdateCallback();
    }
}

bool LobbyFrame::render(bool& backToConnection) {
    bool stayOpen = true; // This class always stays open
    ImGui::SetNextWindowSize(ImVec2(500, 400), ImGuiCond_Once);
    ImGui::Begin("Lobby", nullptr, ImGuiWindowFlags_NoCollapse);

    ImGui::Text("Welcome, %s!", playerName_.c_str());
    ImGui::Separator();

    ImGui::Text("Connected Players:");
    ImGui::BeginChild("Players", ImVec2(0, 250), true);

    {
        // Get the thread-safe list directly from the client every frame.
        std::vector<PlayerInfo> playerList = client_->getPlayerList();

        for (const auto& p : playerList) {
            ImGui::Text("%s [%s]", p.name.c_str(),
                        p.state == PlayerState::Ready ? "Ready" : "Not Ready");
        }
    }

    ImGui::EndChild();

    if (ImGui::Button("Toggle Ready")) {
        client_->toggleReady();
    }

    ImGui::SameLine();

    if (ImGui::Button("Start Game")) {
        client_->sendStartGame();
    }

    // "Leave Lobby" button has been removed.

    ImGui::End();
    return stayOpen;
}



// #include "client/lobby_frame.hpp"
// #include <nlohmann/json.hpp>

// LobbyFrame::LobbyFrame(Client* client, const std::string& playerName)
//     : client_(client), playerName_(playerName) {
//     client_->setUpdateCallback([this](const std::string& message) {
//         if (message.empty()) return;
//         try {
//             auto jsonMsg = nlohmann::json::parse(message);
//             MessageType type = stringToMessageType(jsonMsg.at("action"));
//             // if (type == MessageType::PLAYER_LIST_UPDATE) {
//             //     auto msg = PlayerListUpdateMessage::fromJson(jsonMsg);
//             //     updatePlayerList(msg->players);
//             //}
//         } catch (...) {
//             // ignore invalid messages for now
//         }
//     });
// }


// LobbyFrame::~LobbyFrame() {
//     if (client_) {
//         client_->clearUpdateCallback();
//     }
// }

// // void LobbyFrame::updatePlayerList(const std::vector<PlayerInfo>& players) {
// //     //std::lock_guard<std::mutex> lock(dataMutex_);
// //     playerList_ = players;
// // }

// bool LobbyFrame::render(bool& backToConnection) {
//     bool stayOpen = true;
//     ImGui::SetNextWindowSize(ImVec2(500, 400), ImGuiCond_Once);
//     ImGui::Begin("Lobby", nullptr, ImGuiWindowFlags_NoCollapse);

//     ImGui::Text("Welcome, %s!", playerName_.c_str());
//     ImGui::Separator();

//     ImGui::Text("Connected Players:");
//     ImGui::BeginChild("Players", ImVec2(0, 250), true);


//     {
//         // --- THIS IS THE CHANGE ---
//         // Get the thread-safe list directly from the client every frame.
//         std::vector<PlayerInfo> playerList = client_->getPlayerList();

//         for (const auto& p : playerList) { // <-- Use the local copy
//             ImGui::Text("%s [%s]", p.name.c_str(),
//                         p.state == PlayerState::Ready ? "Ready" : "Not Ready");
//         }
//     }

//     // {
//     //     //std::lock_guard<std::mutex> lock(dataMutex_);
//     //     for (const auto& p : playerList_) {
//     //         ImGui::Text("%s [%s]", p.name.c_str(),
//     //                     p.state == PlayerState::Ready ? "Ready" : "Not Ready");
//     //     }
//     // }

//     ImGui::EndChild();

//     if (ImGui::Button("Toggle Ready")) {
//         client_->toggleReady();
//     }

//     ImGui::SameLine();

//     if (ImGui::Button("Start Game")) {
//         client_->sendStartGame();
//     }

//     ImGui::Spacing();

//     if (ImGui::Button("Leave Lobby")) {
//         //delete client_;
//         //client_ = nullptr;
//         backToConnection = true;
//         stayOpen = false;
//     }

//     ImGui::End();
//     return stayOpen;
// }
