#include "LobbyFrame.hpp"

#include <iostream>
#include <wx/listbox.h>

#include "shared/messages.hpp"

LobbyFrame::LobbyFrame(wxWindow *parent, Client *client) :
    wxFrame(nullptr, wxID_ANY, "Game Lobby", wxDefaultPosition, wxSize(700, 300)), client(client) {
    auto mainSizer = new wxBoxSizer(wxVERTICAL);

    playerList = new wxListBox(this, wxID_ANY);
    mainSizer->Add(playerList, 1, wxALL | wxEXPAND, 10);

    auto readyButton = new wxButton(this, wxID_ANY, "Ready");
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
                    playerList->AppendString(player.name + (player.isReady ? " (Ready)" : ""));
                    if (idx == myIndex) {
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
