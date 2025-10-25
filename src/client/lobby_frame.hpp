#ifndef LOBBYFRAME_HPP
#define LOBBYFRAME_HPP

#include <wx/wx.h>

#include "client.hpp"
#include "main_game_panel.hpp"

/**
 * @class LobbyFrame
 * @brief Lobby window showing connected players and readiness controls.
 */
class LobbyFrame : public wxFrame {
public:
    LobbyFrame(wxWindow *parent, Client *client);

private:
    Client *client_ = nullptr;
    wxListBox *playerListBox_ = nullptr;
    wxRadioBox *rolePreferenceRadio_ = nullptr;
    wxButton *setRolePreferenceButton_ = nullptr;
    wxButton *readyButton_ = nullptr;
    wxButton *startGameButton_ = nullptr;

    /**
     * @brief Toggles the ready state on the connected client.
     */
    void OnReadyButtonClicked(wxCommandEvent &event);
    /**
     * @brief Requests the server to start the game.
     */
    void OnStartGameButtonClicked(wxCommandEvent &event);
    /**
     * @brief Sends the preferred role selected via the radio box.
     */
    void OnSetRolePreferenceButtonClicked(wxCommandEvent &event);
    /**
     * @brief Applies updates received from the networking layer.
     */
    void OnServerUpdate(wxThreadEvent &event);
};

#endif // LOBBYFRAME_HPP
