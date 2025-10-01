#include "MainGamePanel.hpp"

#include <wx/sizer.h>

#include <iostream>
#include <nlohmann/json.hpp>

#include "shared/messages.hpp"

MainGameFrame::MainGameFrame(const wxString &title, Client *client, const std::string &announcement) :
    wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(600, 400)), client(client) {
    auto panel = new wxPanel(this, wxID_ANY);
    auto *sizer = new wxBoxSizer(wxVERTICAL);

    announcementText = new wxStaticText(panel, wxID_ANY,
                                        wxString::Format("%s", announcement.empty() ? "Game started." : announcement),
                                        wxDefaultPosition, wxDefaultSize, wxALIGN_CENTER_HORIZONTAL);
    announcementText->SetFont(wxFontInfo(14).Bold());
    sizer->AddStretchSpacer();
    sizer->Add(announcementText, 0, wxALIGN_CENTER_HORIZONTAL | wxALL, 10);
    sizer->AddStretchSpacer();

    panel->SetSizerAndFit(sizer);
    SetClientSize(panel->GetBestSize());

    client->setUpdateCallback([this](const std::string &message) {
        if (message.empty()) {
            return;
        }

        try {
            auto json = nlohmann::json::parse(message);
            auto parsedMessage = Message::fromJson(json);
            if (parsedMessage->getMessageType() == MessageType::GAME_START_NOTIFICATION) {
                auto *followUp = static_cast<GameStartNotificationMessage *>(parsedMessage.get());
                announcementText->SetLabel(followUp->announcement);
            }
        } catch (const std::exception &ex) {
            std::cerr << "Failed to handle message in main frame: " << ex.what() << std::endl;
        }
    });
}
