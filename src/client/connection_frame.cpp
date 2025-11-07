#include "client/connection_frame.hpp"
#include <chrono>
#include <random>
#include <cstring>

ConnectionFrame::ConnectionFrame() {
    strncpy(serverAddress_, "127.0.0.1", sizeof(serverAddress_));
    strncpy(portStr_, "12345", sizeof(portStr_));
    playerName_[0] = '\0';
}

std::string ConnectionFrame::randNameGenerator() {
    std::vector<std::string> adjectives = {
        "Swift", "Curious", "Agile", "Calm", "Bold", "Bright",
        "Clever", "Lucky", "Nimble", "Rapid", "Silent", "Brave"};
    std::vector<std::string> nouns = {
        "Thread", "Signal", "Packet", "Mutex", "Channel", "Socket",
        "Process", "Worker", "Handler", "Stream", "Timer"};

    std::mt19937 rng(static_cast<unsigned int>(
        std::chrono::steady_clock::now().time_since_epoch().count()));
    std::uniform_int_distribution<size_t> adjDist(0, adjectives.size() - 1);
    std::uniform_int_distribution<size_t> nounDist(0, nouns.size() - 1);

    return adjectives[adjDist(rng)] + " " + nouns[nounDist(rng)];
}

Client* ConnectionFrame::render(bool& switchToLobby) {
    if (!initialized_) {
        std::string randName = randNameGenerator();
        strncpy(playerName_, randName.c_str(), sizeof(playerName_));
        playerName_[sizeof(playerName_) - 1] = '\0';
        initialized_ = true;
    }

    Client* newClient = nullptr;

    ImGui::SetNextWindowSize(ImVec2(400, 250), ImGuiCond_Always);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));

    ImGui::Begin("Connect to Server", nullptr,
                 ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

    ImGui::InputText("Server Address", serverAddress_, IM_ARRAYSIZE(serverAddress_));
    ImGui::InputText("Port", portStr_, IM_ARRAYSIZE(portStr_));
    ImGui::InputText("Player Name", playerName_, IM_ARRAYSIZE(playerName_));

    ImGui::Spacing();

    if (ImGui::Button("Connect", ImVec2(-1, 0))) {
        try {
            std::string server(serverAddress_);
            int port = std::stoi(portStr_);
            std::string name(playerName_);
            newClient = new Client(server, port, name);
            switchToLobby = true;
        } catch (const std::exception& e) {
            ImGui::OpenPopup("Connection Error");
        }
    }

    if (ImGui::BeginPopupModal("Connection Error", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Failed to connect to server!");
        if (ImGui::Button("OK")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    ImGui::End();
    return newClient;
}
