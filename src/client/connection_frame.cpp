#include "connection_frame.hpp"

#include <wx/sizer.h>

#include <chrono>
#include <cstdlib>
#include <random>
#include <vector>

wxIMPLEMENT_APP(RaceConditionApp);

bool RaceConditionApp::OnInit() {
    wxInitAllImageHandlers();

    auto connectionFrame = new ConnectionFrame(nullptr);
    connectionFrame->Show(true);
    return true;
}

ConnectionFrame::ConnectionFrame(wxWindow *parent) :
    wxFrame(nullptr, wxID_ANY, "Connect to Server", wxDefaultPosition, wxSize(480, 320)) {
    auto verticalLayout = new wxBoxSizer(wxVERTICAL);

    serverAddressField_ = new InputField(this, "Server Address:", 100, "127.0.0.1", 240);
    verticalLayout->Add(serverAddressField_, 0, wxTOP | wxLEFT | wxRIGHT, 10);

    portField_ = new InputField(this, "Port:", 100, "12345", 240);
    verticalLayout->Add(portField_, 0, wxTOP | wxLEFT | wxRIGHT, 10);

    playerNameField_ = new InputField(this, "Player Name:", 100, randNameGenerator(), 240);
    verticalLayout->Add(playerNameField_, 0, wxTOP | wxLEFT | wxRIGHT, 10);

    connectButton_ = new wxButton(this, wxID_ANY, "Connect");
    connectButton_->Bind(wxEVT_BUTTON, &ConnectionFrame::OnConnectButtonClicked, this);
    verticalLayout->Add(connectButton_, 0, wxALIGN_CENTER | wxALL, 12);

    SetSizerAndFit(verticalLayout);
}

void ConnectionFrame::OnConnectButtonClicked(wxCommandEvent &event) {
    std::string serverAddress = serverAddressField_->getValue().ToStdString();
    int port = std::stoi(portField_->getValue().ToStdString());
    std::string playerName = playerNameField_->getValue().ToStdString();

    try {
        auto client = new Client(serverAddress, port, playerName);
        auto lobbyFrame = new LobbyFrame(this, client);

        wxPoint currentPos = GetPosition();
        lobbyFrame->SetPosition(currentPos);
        lobbyFrame->Show(true);

        Close();
    } catch (const std::runtime_error &e) {
        wxMessageBox("Failed to connect to server: " + std::string(e.what()), "Error", wxOK | wxICON_ERROR);
    }
}

wxString ConnectionFrame::randNameGenerator() const {
    std::vector<std::string> adjectives = {"Swift",  "Curious", "Agile",  "Calm",  "Bold",   "Bright",
                                           "Clever", "Lucky",   "Nimble", "Rapid", "Silent", "Brave"};
    std::vector<std::string> nouns = {"Thread",  "Signal", "Packet", "Mutex",   "Channel", "Socket",
                                      "Process", "Signal", "Worker", "Handler", "Stream",  "Timer"};

    std::mt19937 rng(static_cast<unsigned int>(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::uniform_int_distribution<size_t> adjDist(0, adjectives.size() - 1);
    std::uniform_int_distribution<size_t> nounDist(0, nouns.size() - 1);

    return wxString(adjectives[adjDist(rng)] + " " + nouns[nounDist(rng)]);
}
