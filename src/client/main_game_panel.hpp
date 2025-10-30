#ifndef MAINGAMEPANEL_HPP
#define MAINGAMEPANEL_HPP

#include <wx/wx.h>

#include <string>

#include "client/client.hpp"
#include "shared/game_state.hpp"

/**
 * @class MainGameFrame
 * @brief Lightweight placeholder frame shown after the lobby hands control to the active game.
 *
 * The real gameplay UI is still a TODO; for now this frame simply displays the server announcement and keeps the
 * client object alive so networking continues.
 */
class MainGameFrame : public wxFrame {
public:
    /**
     * @brief Creates the placeholder window and renders the announcement text from the server.
     */
    MainGameFrame(const wxString &title, Client *client, const GameState &initialState,
                  const std::string &announcement);

private:
    Client *client_ = nullptr;
    wxStaticText *announcementText_ = nullptr;
    wxStaticText *roleLabel_ = nullptr;
    wxButton *debugMoveButton_ = nullptr;

    /**
     * @brief Handles debug move button clicks and sends a placeholder move to the server.
     */
    void OnDebugMoveButtonClicked(wxCommandEvent &event);

    /**
     * @brief Applies game updates forwarded by the networking layer.
     */
    void OnServerUpdate(wxThreadEvent &event);

    void ApplyGameState(const GameState &state);
};

#endif // MAINGAMEPANEL_HPP
