#ifndef CONNECTIONFRAME_HPP
#define CONNECTIONFRAME_HPP

#include <wx/wx.h>

#include "gui_helpers.hpp"
#include "lobby_frame.hpp"

/**
 * @brief Minimal wxWidgets bootstrapper for the lobby client.
 */
class RaceConditionApp : public wxApp {
public:
    bool OnInit() override;
};

/**
 * @class ConnectionFrame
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
     */
    wxString randNameGenerator() const;

    InputField *serverAddressField_ = nullptr;
    InputField *portField_ = nullptr;
    InputField *playerNameField_ = nullptr;
    wxButton *connectButton_ = nullptr;

    /**
     * @brief Attempts to connect to the server and opens the lobby.
     */
    void OnConnectButtonClicked(wxCommandEvent &event);
};

#endif // CONNECTIONFRAME_HPP
