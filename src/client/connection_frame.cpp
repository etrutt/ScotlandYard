#include "connection_frame.hpp"

// ImGui includes
#include "imgui.h"
#include "imgui_stdlib.h"

// Standard library includes for randNameGenerator
#include <chrono>
#include <iostream> // For error logging
#include <random>
#include <string>
#include <vector>

ConnectionFrame::ConnectionFrame() {
    // Set default values for the text fields
    serverAddressBuffer_ = "127.0.0.1";
    portBuffer_ = "12345";
    // Player Name starts empty -> forces user to enter anything
    playerNameBuffer_ = "";
    connectAttemptPending_ = false;
}

void ConnectionFrame::OnConnectButtonClicked() {
    // Validation: Ensure fields are not empty
    if (serverAddressBuffer_.empty() || portBuffer_.empty() || playerNameBuffer_.empty()) {
        std::cerr << "Validation failed: All fields must be filled." << std::endl;
        return; // Don't set the flag if validation fails
    }
    connectAttemptPending_ = true;
}

bool ConnectionFrame::shouldAttemptConnect() const { return connectAttemptPending_; }

void ConnectionFrame::resetConnectFlag() { connectAttemptPending_ = false; }

void ConnectionFrame::Draw() {
    // Create a fixed, non-collapsible window in the center of the screen
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::Begin("Connect to Server", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
                         ImGuiWindowFlags_AlwaysAutoResize);

    ImGui::PushItemWidth(-1.0f);
    // Server Address
    ImGui::Text("Server Address:");
    ImGui::InputText("##ServerAddress", &serverAddressBuffer_);

    // Port
    ImGui::Text("Port:");
    ImGui::InputText("##Port", &portBuffer_, ImGuiInputTextFlags_CharsDecimal);

    // Player Name
    ImGui::Text("Player Name:");
    ImGui::InputText("##PlayerName", &playerNameBuffer_);

    ImGui::PopItemWidth();

    // Spacer
    ImGui::Dummy(ImVec2(0.0f, 10.0f));

    // Connect Button centered
    float buttonWidth = 120.0f;
    float windowWidth = ImGui::GetWindowSize().x;
    ImGui::SetCursorPosX((windowWidth - buttonWidth) * 0.5f);

    // Add validation feedback: Disable button if any field is empty
    bool fieldsEmpty = serverAddressBuffer_.empty() || portBuffer_.empty() || playerNameBuffer_.empty();
    if (fieldsEmpty)
        ImGui::BeginDisabled(true);
    if (ImGui::Button("Connect", ImVec2(buttonWidth, 0)))
        OnConnectButtonClicked();
    if (fieldsEmpty)
        ImGui::EndDisabled();

    ImGui::End();
}
