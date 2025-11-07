#pragma once
#include <imgui.h>
#include <string>
#include "client/client.hpp"

class ConnectionFrame {
public:
    ConnectionFrame();
    Client* render(bool& switchToLobby);

private:
    std::string randNameGenerator();

    char serverAddress_[128];
    char portStr_[6];
    char playerName_[64];
    bool initialized_ = false;
};
