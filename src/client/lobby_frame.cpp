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


const char *ROLE_LABELS[] = {"None", "Mister X", "Detective"};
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
    ImGui::Begin("Player List", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);

    ImGui::SetWindowFontScale(1.1f);
    ImGui::Text("Player List");
    ImGui::SetWindowFontScale(1.0f);






    if (ImGui::BeginChild("PlayerList", ImVec2(0, 200), true)) {
        
        // Create a table with 3 columns
        // Flags: Resizable (user can drag column width), RowBg (alternating colors), Borders (lines between cells)
        if (ImGui::BeginTable("PlayerTable", 3, ImGuiTableFlags_RowBg)) {

            auto players = client_->getPlayerList();
            int myPlayerId = client_->getPlayerId();

            // "Name" gets exactly 200 pixels
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed, 200.0f);

            // "Status" gets exactly 100 pixels
            ImGui::TableSetupColumn("Status", ImGuiTableColumnFlags_WidthFixed, 100.0f);

            // "Role" takes whatever space is left
            ImGui::TableSetupColumn("Role", ImGuiTableColumnFlags_WidthStretch);

            ImGui::TableHeadersRow();

            for (const auto &player : players) {
                ImGui::TableNextRow();

                // --- Column 1: Name ---
                ImGui::TableNextColumn();
                if (player.id == myPlayerId) {
                    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "You: %s", player.name.c_str());
                } else {
                    ImGui::Text("%s", player.name.c_str());
                }

                // --- Column 2: Status ---
                ImGui::TableNextColumn();
                // Determine text based on state
                std::string statusStr;
                bool isReady = false;
                switch (player.state) {
                    case PlayerState::Ready:    statusStr = "Ready"; isReady = true; break;
                    case PlayerState::InGame:   statusStr = "In Game"; break;
                    case PlayerState::Disconnected: statusStr = "Disconnected"; break;
                    default:                    statusStr = "Not Ready"; break;
                }

                // Optional: Color code the status (Green for Ready)
                if (isReady) {
                    ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.3f, 1.0f), "%s", statusStr.c_str());
                } else {
                    ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "%s", statusStr.c_str());
                }

                // --- Column 3: Role ---
                ImGui::TableNextColumn();
                // Helper function assumed to exist from your previous code
                ImGui::Text("%s", playerRoleDisplayName(player.role).c_str());
            }
            
            ImGui::EndTable();
        }
    }
    ImGui::EndChild();


    // 3. Role Preference (Radio Buttons)
    ImGui::Separator();
    ImGui::SetWindowFontScale(1.1f);
    ImGui::Text("Select Role");
    ImGui::SetWindowFontScale(1.0f);
    int currentRoleIndex = static_cast<int>(selectedRolePreference_);

    for (int i = 0; i < IM_ARRAYSIZE(ROLE_LABELS); i++) {
        if (ImGui::RadioButton(ROLE_LABELS[i], &currentRoleIndex, i)) {
            selectedRolePreference_ = static_cast<RolePreference>(i);
        }
        if (i < IM_ARRAYSIZE(ROLE_LABELS) - 1)
            ImGui::SameLine();
    }

    // 4. Set Preference Button
    ImGui::Separator();

    if (ImGui::Button("Set Preference", ImVec2(120, 0))) {
        HandleSetRolePreference();
    }
    ImGui::SameLine();
    // 5. Ready/Cancel Button
    const char *readyLabel = isReady_ ? "Cancel Ready" : "Ready";
    if (ImGui::Button(readyLabel, ImVec2(120, 0))) {
        if (!strcmp(readyLabel, "Ready")) HandleSetRolePreference();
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
