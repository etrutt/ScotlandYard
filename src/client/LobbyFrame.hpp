#ifndef LOBBYFRAME_HPP
#define LOBBYFRAME_HPP

#include <wx/wx.h>

#include "MainGamePanel.hpp"
#include "client.hpp"

/**
 * @class LobbyFrame
 * @brief Lobby window showing connected players and readiness controls.
 */
class LobbyFrame : public wxFrame {
public:
    LobbyFrame(wxWindow *parent, Client *client);

private:
    Client *client;
    wxListBox *playerList = nullptr;
    wxRadioBox *selectPrefernceRadio = nullptr;
    wxButton *setRolePreferenceButton = nullptr;
    wxButton *readyButton = nullptr;
    wxButton *startGameButton = nullptr;

    void OnReadyButtonClicked(wxCommandEvent &event);
    void OnStartGameButtonClicked(wxCommandEvent &event);
    void OnSetRolePreferenceButtonClicked(wxCommandEvent &event);
    void OnServerUpdate(wxThreadEvent &event);
};

#endif // LOBBYFRAME_HPP
