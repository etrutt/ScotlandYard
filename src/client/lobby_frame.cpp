#include "lobby_frame.hpp"

#include <wx/listbox.h>
#include <wx/radiobox.h>

#include <iostream>
#include <string>

#include "shared/messages.hpp"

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
                return " (Not Ready)";
            default:
                return "";
        }
    }
} // namespace

LobbyFrame::LobbyFrame(wxWindow *parent, Client *client) :
    wxFrame(nullptr, wxID_ANY, "Game Lobby", wxDefaultPosition, wxSize(700, 300)), client_(client) {
    auto mainSizer = new wxBoxSizer(wxVERTICAL);

    playerListBox_ = new wxListBox(this, wxID_ANY);
    mainSizer->Add(playerListBox_, 1, wxALL | wxEXPAND, 10);

    wxArrayString roleLabels;
    for (auto role: allPlayerRoles) {
        roleLabels.Add(playerRoleDisplayName(role));
    }

    rolePreferenceRadio_ = new wxRadioBox(this, wxID_ANY, wxT("Select Role"), wxDefaultPosition, wxDefaultSize,
                                          roleLabels, 1, wxRA_SPECIFY_COLS);
    mainSizer->Add(rolePreferenceRadio_, 1, wxALL | wxEXPAND, 10);

    setRolePreferenceButton_ = new wxButton(this, wxID_ANY, "Set Preference", wxDefaultPosition, wxDefaultSize, 0);
    setRolePreferenceButton_->Bind(wxEVT_BUTTON, &LobbyFrame::OnSetRolePreferenceButtonClicked, this);
    mainSizer->Add(setRolePreferenceButton_, 0, wxALIGN_CENTER | wxALL, 5);

    readyButton_ = new wxButton(this, wxID_ANY, "Ready");
    readyButton_->Bind(wxEVT_BUTTON, &LobbyFrame::OnReadyButtonClicked, this);
    mainSizer->Add(readyButton_, 0, wxALIGN_CENTER | wxALL, 5);

    startGameButton_ = new wxButton(this, wxID_ANY, "Start Game");
    startGameButton_->Bind(wxEVT_BUTTON, &LobbyFrame::OnStartGameButtonClicked, this);
    startGameButton_->Enable(false);
    mainSizer->Add(startGameButton_, 0, wxALIGN_CENTER | wxALL, 5);

    client_->setUpdateCallback([this](const std::string &message) {
        wxThreadEvent *evt = new wxThreadEvent(wxEVT_THREAD, wxID_ANY);
        evt->SetString(message);
        wxQueueEvent(this, evt);
    });

    Bind(wxEVT_THREAD, &LobbyFrame::OnServerUpdate, this);
    SetSizerAndFit(mainSizer);
}

void LobbyFrame::OnSetRolePreferenceButtonClicked(wxCommandEvent &event) {
    const int selectionIndex = rolePreferenceRadio_->GetSelection();
    const PlayerRole selectedRole = allPlayerRoles[selectionIndex];

    std::cout << "Preferred role: " << playerRoleDisplayName(selectedRole) << std::endl;
    client_->sendRolePreference(selectedRole);
}

void LobbyFrame::OnReadyButtonClicked(wxCommandEvent &event) {
    // The prototype treats the player id as the lobby list index.
    const auto state = client_->getPlayerList()[client_->getPlayerId()].state;
    const std::string label = state == PlayerState::Ready ? "Cancel" : "Ready";
    readyButton_->SetLabel(label);
    client_->toggleReady();
}

void LobbyFrame::OnStartGameButtonClicked(wxCommandEvent &event) { client_->sendStartGame(); }

void LobbyFrame::OnServerUpdate(wxThreadEvent &event) {
    if (!event.GetString().IsEmpty()) {
        nlohmann::json messageJson = nlohmann::json::parse(event.GetString().ToStdString());
        auto message = Message::fromJson(messageJson);

        switch (message->getMessageType()) {
            case MessageType::PLAYER_LIST_UPDATE: {
                playerListBox_->Clear();

                const int myPlayerId = client_->getPlayerId();
                int idx = 0;
                int selectedIdx = wxNOT_FOUND;

                for (const auto &player: client_->getPlayerList()) {
                    std::string label = player.name + formatPlayerStateSuffix(player.state);
                    if (player.role != PlayerRole::None) {
                        label += " - " + playerRoleDisplayName(player.role);
                    }
                    playerListBox_->AppendString(label);
                    if (player.id == myPlayerId) {
                        selectedIdx = idx;
                        std::string buttonLabel = player.state == PlayerState::Ready ? "Cancel" : "Ready";
                        readyButton_->SetLabel(buttonLabel);
                    }
                    ++idx;
                }

                if (selectedIdx != wxNOT_FOUND) {
                    playerListBox_->SetSelection(selectedIdx);
                } else {
                    playerListBox_->DeselectAll();
                }

                startGameButton_->Enable(client_->areAllPlayersReady());
                break;
            }
            case MessageType::GAME_START_NOTIFICATION: {
                auto *startMessage = static_cast<GameStartNotificationMessage *>(message.get());
                auto mainGameFrame =
                        new MainGameFrame("Race-Condition Prototype", client_, startMessage->gameState, "Start Game");

                wxPoint currentPos = GetPosition();
                mainGameFrame->SetPosition(currentPos);
                mainGameFrame->Show(true);
                Close();
                break;
            }
            default:
                std::cerr << "Unexpected message type in lobby: " << static_cast<int>(message->getMessageType())
                          << std::endl;
        }
    }
}
