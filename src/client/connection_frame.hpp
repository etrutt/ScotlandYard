#ifndef CONNECTIONFRAME_HPP
#define CONNECTIONFRAME_HPP

#include <wx/wx.h>

#include "gui_helpers.hpp"
#include "lobby_frame.hpp"

/**
 * @class RaceConditionApp
 * @brief Thin wxWidgets entry point that spins up the initial connection dialog.
 */
class RaceConditionApp : public wxApp {
public:
    bool OnInit() override;
};

/**
 * @class ConnectionFrame
 * @brief Modal dialog prompting the user for server address, port, and nickname before joining the lobby.
 *
 * The frame simply collects data and notifies the application when the user confirms. Any validation or network calls
 * are delegated to code listening to the connect button event.
 */
class ConnectionFrame : public wxFrame {
public:
    explicit ConnectionFrame(wxWindow *parent);

    wxString getServerAddress() const { return serverAddressField_->getValue(); }
    wxString getPort() const { return portField_->getValue(); }
    wxString getPlayerName() const { return playerNameField_->getValue(); }

private:
    /**
     * @brief Generates a fun default player name to pre-fill the form.
     *
     * Keeps the dialog from appearing empty and nudges players to join quickly during demos.
     */
    wxString randNameGenerator() const;

    InputField *serverAddressField_ = nullptr;
    InputField *portField_ = nullptr;
    InputField *playerNameField_ = nullptr;
    wxButton *connectButton_ = nullptr;

    /**
     * @brief Attempts to connect to the server and opens the lobby.
     *
     * Reads values from the input fields, validates basic format, and delegates connection setup to the application.
     */
    void OnConnectButtonClicked(wxCommandEvent &event);
};

#endif // CONNECTIONFRAME_HPP
