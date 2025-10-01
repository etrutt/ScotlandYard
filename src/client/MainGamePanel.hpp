#ifndef GUI_HPP
#define GUI_HPP

#include <wx/wx.h>

#include <string>

#include "client/client.hpp"

class MainGameFrame : public wxFrame {
public:
    MainGameFrame(const wxString &title, Client *client, const std::string &announcement);

private:
    Client *client;
    wxStaticText *announcementText = nullptr;
};

#endif // GUI_HPP
