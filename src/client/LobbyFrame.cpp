#include "LobbyFrame.hpp"

#include <wx/listbox.h>
#include <wx/radiobox.h>

#include <iostream>
#include <string>

#include "shared/messages.hpp"

namespace {
    std::string formatStateSuffix(PlayerState state) {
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
    wxFrame(nullptr, wxID_ANY, "Game Lobby", wxDefaultPosition, wxSize(700, 300)), client(client) {
    auto mainSizer = new wxBoxSizer(wxVERTICAL);

    playerList = new wxListBox(this, wxID_ANY);
    mainSizer->Add(playerList, 1, wxALL | wxEXPAND, 10);

    wxArrayString roleLabels;
    for (auto role: allPlayerRoles) {
        roleLabels.Add(playerRoleDisplayName(role));
    }

    selectPrefernceRadio = new wxRadioBox(this, wxID_ANY, wxT("Select Role"), wxDefaultPosition, wxDefaultSize,
                                          roleLabels, 1, wxRA_SPECIFY_COLS);
    mainSizer->Add(selectPrefernceRadio, 1, wxALL | wxEXPAND, 10);

    setRolePreferenceButton = new wxButton(this, wxID_ANY, "Set Preference", wxDefaultPosition, wxDefaultSize, 0);
    setRolePreferenceButton->Bind(wxEVT_BUTTON, &LobbyFrame::OnSetRolePreferenceButtonClicked, this);
    mainSizer->Add(setRolePreferenceButton, 0, wxALIGN_CENTER | wxALL, 5);

    readyButton = new wxButton(this, wxID_ANY, "Ready");
    readyButton->Bind(wxEVT_BUTTON, &LobbyFrame::OnReadyButtonClicked, this);
    mainSizer->Add(readyButton, 0, wxALIGN_CENTER | wxALL, 5);

    startGameButton = new wxButton(this, wxID_ANY, "Start Game");
    startGameButton->Bind(wxEVT_BUTTON, &LobbyFrame::OnStartGameButtonClicked, this);
    startGameButton->Enable(false);
    mainSizer->Add(startGameButton, 0, wxALIGN_CENTER | wxALL, 5);

    client->setUpdateCallback([this](const std::string &message) {
        wxThreadEvent *evt = new wxThreadEvent(wxEVT_THREAD, wxID_ANY);
        evt->SetString(message);
        wxQueueEvent(this, evt);
    });

    Bind(wxEVT_THREAD, &LobbyFrame::OnServerUpdate, this);
    SetSizerAndFit(mainSizer);
}

void LobbyFrame::OnSetRolePreferenceButtonClicked(wxCommandEvent &event) {
    const int selection_idx = selectPrefernceRadio->GetSelection();
    const PlayerRole selectedRole = allPlayerRoles[selection_idx];

    std::cout << "Preferred role: " << playerRoleDisplayName(selectedRole) << std::endl;
    client->sendRolePreference(selectedRole);
}

void LobbyFrame::OnReadyButtonClicked(wxCommandEvent &event) { client->sendReady(); }

void LobbyFrame::OnStartGameButtonClicked(wxCommandEvent &event) { client->sendStartGame(); }

void LobbyFrame::OnServerUpdate(wxThreadEvent &event) {
    if (!event.GetString().IsEmpty()) {
        nlohmann::json messageJson = nlohmann::json::parse(event.GetString().ToStdString());
        auto message = Message::fromJson(messageJson);

        switch (message->getMessageType()) {
            case MessageType::PLAYER_LIST_UPDATE: {
                playerList->Clear();

                const int myIndex = client->getPlayerIndex();
                int idx = 0;
                int selectedIdx = wxNOT_FOUND;

                for (const auto &player: client->getPlayerList()) {
                    std::string label = player.name + formatStateSuffix(player.state);
                    if (player.role != PlayerRole::None) {
                        label += " - " + playerRoleDisplayName(player.role);
                    }
                    playerList->AppendString(label);
                    if (player.id == myIndex) {
                        selectedIdx = idx;
                    }
                    ++idx;
                }

                if (selectedIdx != wxNOT_FOUND) {
                    playerList->SetSelection(selectedIdx);
                } else {
                    playerList->DeselectAll();
                }

                startGameButton->Enable(client->areAllPlayersReady());
                break;
            }
            case MessageType::GAME_START_NOTIFICATION: {
                auto *startMessage = static_cast<GameStartNotificationMessage *>(message.get());
                auto mainGameFrame = new MainGameFrame("Race-Condition Prototype", client, startMessage->announcement);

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
