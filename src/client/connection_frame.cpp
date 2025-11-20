#include "connection_frame.hpp"

// ImGui includes
#include "imgui.h"
#include "imgui_stdlib.h" // Required for ImGui::InputText with std::string

// Standard library includes for randNameGenerator
#include <chrono>
#include <iostream> // For error logging
#include <random>
#include <string>
#include <vector>

/**
 * @brief Constructor: Initializes default values for the input buffers.
 */
ConnectionFrame::ConnectionFrame(void *parent) {
    // (parent is ignored)

    // Set default values for the text fields
    serverAddressBuffer_ = "127.0.0.1";
    portBuffer_ = "12345";
    playerNameBuffer_ = ""; // Player name starts empty to force user input

    connectAttemptPending_ = false;
}

/**
 * @brief Generates a fun default player name to pre-fill the form.
 * (Copied from your original wxWidgets implementation)
 */


/**
 * @brief Internal helper called when the ImGui button is pressed.
 * It simply sets the flag for the main loop to handle.
 */
void ConnectionFrame::OnConnectButtonClicked() {
    // The original wxWidgets OnConnectButtonClicked logic (creating Client, LobbyFrame,
    // and closing) is now handled in the main.cpp render loop.
    // This function's only job is to signal that loop.

    // Validation: Ensure fields are not empty
    if (serverAddressBuffer_.empty() || portBuffer_.empty() || playerNameBuffer_.empty()) {
        std::cerr << "Validation failed: All fields must be filled." << std::endl;
        return; // Don't set the flag if validation fails
    }

    connectAttemptPending_ = true;
}

/**
 * @brief Checks if the 'Connect' button was clicked in the last frame.
 */
bool ConnectionFrame::shouldAttemptConnect() const { return connectAttemptPending_; }

/**
 * @brief Resets the internal flag after the connection attempt is processed.
 */
void ConnectionFrame::resetConnectFlag() { connectAttemptPending_ = false; }

/**
 * @brief Draws the entire connection dialog window using ImGui calls.
 */
void ConnectionFrame::Draw() {
    // Create a fixed, non-collapsible window in the center of the screen
    // This mimics the behavior of the original dialog box.
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::Begin("Connect to Server", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::PushItemWidth(-1.0f);
    // Server Address
    ImGui::Text("Server Address:");
    // Use ImGui::InputText with std::string (requires imgui_stdlib.h)
    ImGui::InputText("##ServerAddress", &serverAddressBuffer_);

    // Port
    ImGui::Text("Port:");
    ImGui::InputText("##Port", &portBuffer_, ImGuiInputTextFlags_CharsDecimal);

    // Player Name
    ImGui::Text("Player Name:");
    ImGui::InputText("##PlayerName", &playerNameBuffer_);

    ImGui::PopItemWidth();

    ImGui::Dummy(ImVec2(0.0f, 10.0f)); // Spacer

    // Connect Button
    // We center the button by calculating its position
    float buttonWidth = 120.0f;
    float windowWidth = ImGui::GetWindowSize().x;
    ImGui::SetCursorPosX((windowWidth - buttonWidth) * 0.5f);

    // Add validation feedback: Disable button if any field is empty
    bool fieldsEmpty = serverAddressBuffer_.empty() || portBuffer_.empty() || playerNameBuffer_.empty();
    if (fieldsEmpty) {
        ImGui::BeginDisabled(true); // Disables the button
    }

    if (ImGui::Button("Connect", ImVec2(buttonWidth, 0))) {
        // This replaces the wxEVT_BUTTON bind
        OnConnectButtonClicked();
    }

    if (fieldsEmpty) {
        ImGui::EndDisabled(); // Re-enables controls
    }

    ImGui::End();
}
