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


#include <SDL.h>
#include <SDL_image.h>
#include <SDL_opengl.h>


const char *ROLE_LABELS[] = {"None", "Mister X", "Detective"};

extern bool GuiTesting;
int gui_test_step = 0;


// Helper Functions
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


void LobbyFrame::LoadLobbyImage() {
    if (lobbyImageLoaded_)
        return;

    SDL_Surface *surface = IMG_Load("../assets/connection_example.png");
    if (!surface) {
        std::cerr << "Failed to load image: " << IMG_GetError() << std::endl;
        return;
    }

    // Convert to RGBA32 (ensures OpenGL-compatible format)
    SDL_Surface *rgbaSurface = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(surface);

    if (!rgbaSurface) {
        std::cerr << "Failed to convert surface to RGBA32\n";
        return;
    }

    lobbyImageWidth_ = rgbaSurface->w;
    lobbyImageHeight_ = rgbaSurface->h;

    glGenTextures(1, &lobbyImageTex_);
    glBindTexture(GL_TEXTURE_2D, lobbyImageTex_);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, rgbaSurface->w, rgbaSurface->h, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 rgbaSurface->pixels);

    SDL_FreeSurface(rgbaSurface);
    lobbyImageLoaded_ = true;
}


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
            if (!message) {
                std::cerr << "Ignored malformed lobby message: " << messageString << std::endl;
                continue;
            }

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

                case MessageType::UPDATE_EDITION: {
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


// Draws the actuall LobbyFrame Window
void LobbyFrame::Draw() {
    // Process updates before drawing the new frame
    ProcessServerUpdates();


    // load image once
    if (!lobbyImageLoaded_) {
        LoadLobbyImage();
    }


    // Begin the main lobby window
    ImGui::Begin("Player List", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse |
                         ImGuiWindowFlags_NoTitleBar);


    // ---- IMAGE: centered at the top ----
    if (lobbyImageLoaded_) {
        float windowWidth = ImGui::GetWindowSize().x;
        float imageWidth = (float) lobbyImageWidth_;
        float imageHeight = (float) lobbyImageHeight_;

        // center horizontally
        float offsetX = (windowWidth - imageWidth) * 0.5f;
        if (offsetX < 0)
            offsetX = 0;

        ImGui::SetCursorPosX(offsetX);
        ImGui::Image((void *) (intptr_t) lobbyImageTex_, ImVec2(windowWidth, windowWidth * imageHeight / imageWidth));
    }

    ImGui::Separator();


    ImGui::SetWindowFontScale(1.1f);
    ImGui::Text("Player List");
    ImGui::SetWindowFontScale(1.0f);

    // Childframe with PlayerList
    if (ImGui::BeginChild("PlayerList", ImVec2(0, 200), true)) {

        // Create a table with 3 columns
        if (ImGui::BeginTable("PlayerTable", 3, ImGuiTableFlags_RowBg)) {

            auto players = client_->getPlayerList();
            int myPlayerId = client_->getPlayerId();

            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed, 200.0f);
            ImGui::TableSetupColumn("Status", ImGuiTableColumnFlags_WidthFixed, 100.0f);
            ImGui::TableSetupColumn("Role", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableHeadersRow();

            for (const auto &player: players) {
                ImGui::TableNextRow();

                // show Name
                ImGui::TableNextColumn();
                bool isHostPlayer = (!players.empty() && players.front().id == player.id);
                if (player.id == myPlayerId) {
                    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "You: %s", player.name.c_str());
                } else {
                    ImGui::Text("%s", player.name.c_str());
                }

                // show Ready or not
                ImGui::TableNextColumn();
                std::string statusStr;
                bool isReady = false;
                switch (player.state) {
                    case PlayerState::Ready:
                        statusStr = "Ready";
                        isReady = true;
                        break;
                    // could add case Disconnected
                    default:
                        statusStr = "Not Ready";
                        break;
                }

                // color Code
                if (isReady) {
                    ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.3f, 1.0f), "%s", statusStr.c_str());
                } else {
                    ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "%s", statusStr.c_str());
                }

                // show Role Preference
                ImGui::TableNextColumn();
                std::string roleLabel = playerRoleDisplayName(player.role);
                if (isHostPlayer) {
                    roleLabel += " (Host)";
                }
                ImGui::Text("%s", roleLabel.c_str());
            }

            ImGui::EndTable();
        }
    }
    ImGui::EndChild();


    // Select Role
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

    ImGui::Separator();
    ImGui::SetWindowFontScale(1.1f);
    ImGui::Text("Game Settings");
    ImGui::SetWindowFontScale(1.0f);

    // Get the current edition from the client's local state to display it
    GameEdition currentEdition = client_->getTempEdition();

    if (isHost_) {
        // HOST VIEW: Show a ComboBox to change the edition
        const char *edition_items[] = {"Swiss Edition", "Original (London)"};
        int current_item_idx = (currentEdition == GameEdition::SWISS) ? 0 : 1;
        const char *combo_preview_value = edition_items[current_item_idx];

        if (ImGui::BeginCombo("Map Edition", combo_preview_value)) {
            for (int n = 0; n < IM_ARRAYSIZE(edition_items); n++) {
                const bool is_selected = (current_item_idx == n);
                if (ImGui::Selectable(edition_items[n], is_selected)) {
                    // Host selected a new edition
                    GameEdition newEdition = (n == 0) ? GameEdition::SWISS : GameEdition::ORIGINAL;

                    // Send the message to the server
                    // Make sure you include "shared/messages.hpp" in this file
                    client_->sendNewEdition(newEdition);
                }

                // Set the initial focus when opening the combo (scrolling + keyboard navigation support)
                if (is_selected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
    } else {
        // GUEST VIEW: Read-only text
        const char *editionLabel = (currentEdition == GameEdition::SWISS) ? "Swiss Edition" : "Original (London)";
        ImGui::Text("Map Edition: ");
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "%s", editionLabel);
    }


    // Button For setting Preference
    if (ImGui::Button("Set Preference", ImVec2(120, 0))) {
        HandleSetRolePreference();
    }
    ImGui::SameLine();


    // for GuiTesting flag and trying to dodge race condtions
    if (GuiTesting) {
        int id = client_->getPlayerId();

        if (gui_test_step < id * 30) {
            gui_test_step++;
        } else if (gui_test_step == id * 30) {
            isReady_ = true;
            HandleReadyToggle();
            gui_test_step++;
        }
    }

    // Ready Button
    const char *readyLabel = isReady_ ? "Cancel Ready" : "Ready";
    if (ImGui::Button(readyLabel, ImVec2(120, 0))) {
        if (!strcmp(readyLabel, "Ready"))
            HandleSetRolePreference();
        HandleReadyToggle();
    }

    // Start Game Button
    ImGui::SameLine();
    ImGui::BeginDisabled(!isHost_ || !client_->areAllPlayersReady());
    if (ImGui::Button("Start Game", ImVec2(120, 0))) {
        HandleStartGame();
    }
    ImGui::EndDisabled();

    ImGui::End();
}
