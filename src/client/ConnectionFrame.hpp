#ifndef CONNECTIONFRAME_HPP
#define CONNECTIONFRAME_HPP

#include <wx/wx.h>

#include "LobbyFrame.hpp"
#include "guiHelpers.hpp"

class RaceConditionApp : public wxApp {
public:
    bool OnInit() override;
};

class ConnectionFrame : public wxFrame {
public:
    explicit ConnectionFrame(wxWindow *parent);

    wxString GetServerAddress() const { return serverAddressField->getValue(); }
    wxString GetPort() const { return portField->getValue(); }
    wxString getPlayerName() const { return playerNameField->getValue(); }

private:
    wxString randNameGenerator() const;

    InputField *serverAddressField = nullptr;
    InputField *portField = nullptr;
    InputField *playerNameField = nullptr;
    wxButton *connectButton = nullptr;

    void OnConnectButtonClicked(wxCommandEvent &event);
};

#endif // CONNECTIONFRAME_HPP
