#ifndef LOBBYFRAME_HPP
#define LOBBYFRAME_HPP

#include <wx/wx.h>

#include "client.hpp"
#include "main_game_panel.hpp"

/**
 * @class LobbyFrame
 * @brief Main lobby window listing players, role preferences, and ready controls.
 *
 * The frame mirrors server-side lobby updates by subscribing to Client notifications and exposes a handful of UI
 * handlers that send the corresponding protocol messages back to the server.
 */
class LobbyFrame : public wxFrame {
public:
    /**
     * @brief Builds the lobby UI and wires up event handlers to the provided client instance.
     */
    LobbyFrame(wxWindow *parent, Client *client);

private:
    Client *client_ = nullptr;
    wxListBox *playerListBox_ = nullptr;
    wxRadioBox *rolePreferenceRadio_ = nullptr;
    wxButton *setRolePreferenceButton_ = nullptr;
    wxButton *readyButton_ = nullptr;
    wxButton *startGameButton_ = nullptr;

    /**
     * @brief Toggles the ready state for the local client.
     *
     * Updates the button label instantly and pushes the state change to the server.
     */
    void OnReadyButtonClicked(wxCommandEvent &event);

    /**
     * @brief Requests the server to start the game.
     *
     * Only enabled for the host; forwards the intent even if not all players are ready (server double-checks).
     */
    void OnStartGameButtonClicked(wxCommandEvent &event);

    /**
     * @brief Sends the preferred role selected via the radio box.
     *
     * The button keeps the UI honest—radio changes do nothing until this handler fires.
     */
    void OnSetRolePreferenceButtonClicked(wxCommandEvent &event);

    /**
     * @brief Applies lobby updates delivered by the networking layer.
     *
     * Runs on the UI thread; rebuilds the player list and toggles controls based on readiness.
     */
    void OnServerUpdate(wxThreadEvent &event);
};

#endif // LOBBYFRAME_HPP
