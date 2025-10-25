#ifndef MAINGAMEPANEL_HPP
#define MAINGAMEPANEL_HPP

#include <wx/wx.h>

#include <string>

#include "client/client.hpp"

/**
 * @class MainGameFrame
 * @brief Minimal placeholder window shown once the game starts.
 */
class MainGameFrame : public wxFrame {
public:
    MainGameFrame(const wxString &title, Client *client, const std::string &announcement);

private:
    Client *client_ = nullptr;
    wxStaticText *announcementText_ = nullptr;
};

#endif // MAINGAMEPANEL_HPP
