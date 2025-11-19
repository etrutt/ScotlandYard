#include "lobby_frame.hpp"
#include "imgui.h" // Essential for ImGui drawing

// Standard libraries and synchronization
#include <algorithm>
#include <iostream>
#include <mutex>
#include <string>
#include <vector>

// External Dependencies confirmed by headers
#include <nlohmann/json.hpp>
#include "client.hpp"
#include "shared/game_state.hpp"
#include "shared/messages.hpp"
#include "shared/player_info.hpp"
#include "shared/player_types.hpp"


const char *ROLE_LABELS[] = {"Any", "MisterX", "Detective"};
// =========================================================================================
// HELPER FUNCTIONS
// =========================================================================================

namespace {
    std::string formatPlayerStateSuffix(PlayerState state) {
        switch (state) {
            case PlayerState::Ready:
                return " (Ready)";
            case PlayerState::InGame:
                return " (In Game)";
            case PlayerState::Disconnected:
                return " (Disconnected)";
            case PlayerState::Lobby:
            default:
                return " (Not Ready)";
        }
    }

    PlayerRole mapPreferenceToRole(LobbyFrame::RolePreference pref) {
        int index = static_cast<int>(pref);

        if (index >= 0 && index < allPlayerRoles.size()) {
            return allPlayerRoles[index];
        }
        return PlayerRole::None;
    }
} // namespace

// =========================================================================================
// LOBBYFRAME IMPLEMENTATION
// =========================================================================================

LobbyFrame::LobbyFrame(Client *client) : client_(client) {
    isReady_ = false;
    isHost_ = false;
    selectedRolePreference_ = RolePreference::ANY;


    client_->setUpdateCallback([this](const std::string &message) {
        std::lock_guard<std::mutex> lock(this->updateMutex_);
        this->pendingUpdates_.push_back(message);
    });
}

// --- Public State Accessor ---

bool LobbyFrame::checkGameStart(GameState &outGameState) {
    std::lock_guard<std::mutex> lock(updateMutex_);
    if (shouldStartGame_) {
        outGameState = std::move(initialGameState_); // Move data out
        shouldStartGame_ = false; // Consume the signal
        return true;
    }
    return false;
}

// --- Handlers (UI -> Client) ---

void LobbyFrame::HandleReadyToggle() { client_->toggleReady(); }

void LobbyFrame::HandleStartGame() { client_->sendStartGame(); }

void LobbyFrame::HandleSetRolePreference() {
    const PlayerRole selectedRole = mapPreferenceToRole(selectedRolePreference_);
    client_->sendRolePreference(selectedRole);
}

// --- Update Processor (Client Thread -> UI Thread) ---

void LobbyFrame::ProcessServerUpdates() {
    std::vector<std::string> updatesToProcess;
    {
        // Safely retrieve updates queued by the client listener thread
        std::lock_guard<std::mutex> lock(updateMutex_);
        updatesToProcess.swap(pendingUpdates_);
    }

    for (const auto &messageString: updatesToProcess) {
        try {
            nlohmann::json messageJson = nlohmann::json::parse(messageString);
            auto message = Message::fromJson(messageJson);

            switch (message->getMessageType()) {
                case MessageType::PLAYER_LIST_UPDATE: {
                    // Update internal state based on the cached list in the client
                    UpdateStateFromPlayerList(client_->getPlayerList());
                    break;
                }
                case MessageType::GAME_START_NOTIFICATION: {
                    // Signal UI thread to transition on the next Draw() call
                    auto *startMessage = static_cast<GameStartNotificationMessage *>(message.get());

                    // Critical section for state transition
                    std::lock_guard<std::mutex> lock(updateMutex_);
                    initialGameState_ = startMessage->gameState;
                    shouldStartGame_ = true;
                    break;
                }
                default:
                    std::cerr << "Unexpected message type in lobby: " << static_cast<int>(message->getMessageType())
                              << std::endl;
            }
        } catch (const std::exception &e) {
            std::cerr << "Error processing server message: " << e.what() << std::endl;
        }
    }
}

// Updates local state flags after a PlayerListUpdate
void LobbyFrame::UpdateStateFromPlayerList(const std::vector<PlayerInfo> &list) {
    const int myPlayerId = client_->getPlayerId();

    // Determine Host status (Assuming host is the first player)
    isHost_ = (!list.empty() && list[0].id == myPlayerId);

    // Update the local ready state flag for button labeling
    auto it = std::find_if(list.begin(), list.end(), [myPlayerId](const PlayerInfo &p) { return p.id == myPlayerId; });

    if (it != list.end()) {
        isReady_ = (it->state == PlayerState::Ready);
    }
}

// --- Draw Function (The Immediate Mode UI) ---

void LobbyFrame::Draw() {
    // 0. Process updates before drawing the new frame
    ProcessServerUpdates();

    // 1. Begin the main lobby window
    ImGui::Begin("Game Lobby", nullptr, ImGuiWindowFlags_AlwaysAutoResize);

    // 2. Player List
    ImGui::Text("**Players**");
    ImGui::BeginChild("PlayerScroll", ImVec2(400, 150), ImGuiChildFlags_Border);

    const auto &fullPlayerList = client_->getPlayerList();
    const int myPlayerId = client_->getPlayerId();

    for (const auto &player: fullPlayerList) {
        std::string label = player.name + formatPlayerStateSuffix(player.state);
        if (player.role != PlayerRole::None) {
            label += " - " + playerRoleDisplayName(player.role);
        }

        // Highlight local player
        if (player.id == myPlayerId) {
            ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(0, 255, 255, 255)); // Cyan highlight
            ImGui::Text("%s", label.c_str());
            ImGui::PopStyleColor();
        } else {
            ImGui::Text("%s", label.c_str());
        }
    }
    ImGui::EndChild();

    // 3. Role Preference (Radio Buttons)
    ImGui::Separator();
    ImGui::Text("**Select Role**");
    int currentRoleIndex = static_cast<int>(selectedRolePreference_);

    for (int i = 0; i < IM_ARRAYSIZE(ROLE_LABELS); i++) {
        if (ImGui::RadioButton(ROLE_LABELS[i], &currentRoleIndex, i)) {
            selectedRolePreference_ = static_cast<RolePreference>(i);
        }
        if (i < IM_ARRAYSIZE(ROLE_LABELS) - 1)
            ImGui::SameLine();
    }

    // 4. Set Preference Button
    if (ImGui::Button("Set Preference")) {
        HandleSetRolePreference();
    }

    ImGui::Separator();

    // 5. Ready/Cancel Button
    const char *readyLabel = isReady_ ? "Cancel Ready" : "Ready";
    if (ImGui::Button(readyLabel, ImVec2(120, 0))) {
        HandleReadyToggle();
    }

    // 6. Start Game Button
    ImGui::SameLine();
    ImGui::BeginDisabled(!isHost_ || !client_->areAllPlayersReady());
    if (ImGui::Button("Start Game", ImVec2(120, 0))) {
        HandleStartGame();
    }
    ImGui::EndDisabled();

    ImGui::End();
}
