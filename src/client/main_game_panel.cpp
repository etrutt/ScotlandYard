/*
#include "main_game_panel.hpp"

#include <wx/button.h>
#include <wx/sizer.h>
#include <wx/thread.h>

#include <algorithm>
#include <iostream>
#include <nlohmann/json.hpp>

#include "shared/messages.hpp"
#include "shared/player_types.hpp"

MainGameFrame::MainGameFrame(const wxString &title, Client *client, const GameState &initialState,
                             const std::string &announcement) :
    wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(600, 400)), client_(client) {
    auto panel = new wxPanel(this, wxID_ANY);
    auto *sizer = new wxBoxSizer(wxVERTICAL);

    announcementText_ = new wxStaticText(panel, wxID_ANY,
                                         wxString::Format("%s", announcement.empty() ? "Game started." : announcement),
                                         wxDefaultPosition, wxDefaultSize, wxALIGN_CENTER_HORIZONTAL);
    announcementText_->SetFont(wxFontInfo(14).Bold());
    sizer->AddStretchSpacer();
    sizer->Add(announcementText_, 0, wxALIGN_CENTER_HORIZONTAL | wxALL, 10);

    roleLabel_ = new wxStaticText(panel, wxID_ANY, "Role: pending assignment", wxDefaultPosition, wxDefaultSize,
                                  wxALIGN_CENTER_HORIZONTAL);
    roleLabel_->SetFont(wxFontInfo(12).Bold());
    sizer->Add(roleLabel_, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, 10);

    debugMoveButton_ = new wxButton(panel, wxID_ANY, "Send Debug Move");
    debugMoveButton_->Bind(wxEVT_BUTTON, &MainGameFrame::OnDebugMoveButtonClicked, this);
    sizer->Add(debugMoveButton_, 0, wxALIGN_CENTER_HORIZONTAL | wxALL, 10);

    sizer->AddStretchSpacer();

    panel->SetSizerAndFit(sizer);
    SetClientSize(panel->GetBestSize());

    client_->setUpdateCallback([this](const std::string &message) {
        wxThreadEvent *evt = new wxThreadEvent(wxEVT_THREAD, wxID_ANY);
        evt->SetString(message);
        wxQueueEvent(this, evt);
    });

    Bind(wxEVT_THREAD, &MainGameFrame::OnServerUpdate, this);

    ApplyGameState(initialState);
}

void MainGameFrame::OnDebugMoveButtonClicked(wxCommandEvent &event) { client_->submitMove(TicketType::Bus, 101); }

void MainGameFrame::OnServerUpdate(wxThreadEvent &event) {
    if (event.GetString().IsEmpty()) {
        return;
    }

    try {
        const auto messageJson = nlohmann::json::parse(event.GetString().ToStdString());
        auto message = Message::fromJson(messageJson);

        if (message->getMessageType() == MessageType::GAME_START_NOTIFICATION) {
            auto *startMessage = static_cast<GameStartNotificationMessage *>(message.get());
            announcementText_->SetLabel("Game started – waiting for first turn.");
            ApplyGameState(startMessage->gameState);
        } else if (message->getMessageType() == MessageType::GAME_STATE_UPDATE) {
            auto *updateMessage = static_cast<GameStateUpdateMessage *>(message.get());
            ApplyGameState(updateMessage->gameState);
        }
    } catch (const std::exception &ex) {
        std::cerr << "Failed to handle message in main frame: " << ex.what() << std::endl;
    }
}

void MainGameFrame::ApplyGameState(const GameState &state) {
    const int myId = client_->getPlayerId();
    auto it = std::find_if(state.players.begin(), state.players.end(),
                           [myId](const PlayerInfo &player) { return player.id == myId; });
    if (it != state.players.end()) {
        roleLabel_->SetLabel(wxString::Format("Role: %s", playerRoleDisplayName(it->role)));
    } else {
        roleLabel_->SetLabel("Role: unknown");
    }
}
*/
