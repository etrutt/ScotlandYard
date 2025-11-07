#pragma once
#include <imgui.h>
#include <string>
#include <vector>
#include "client/client.hpp"
#include "shared/messages.hpp"

class LobbyFrame {
public:
    LobbyFrame(Client* client, const std::string& playerName);
    ~LobbyFrame();
    bool render(bool& backToConnection);

private:
    Client* client_;
    std::string playerName_;
    // No playerList_ or mutex needed here
};



// #pragma once
// #include <imgui.h>
// //#include <mutex>
// #include <string>
// #include <vector>
// #include "client/client.hpp"
// #include "shared/messages.hpp"

// class LobbyFrame {
// public:
//     LobbyFrame(Client* client, const std::string& playerName);
//     ~LobbyFrame();
//     bool render(bool& backToConnection);

// private:
//     Client* client_;
//     std::string playerName_;
//     //std::vector<PlayerInfo> playerList_;
//     //std::mutex dataMutex_;

//     //void updatePlayerList(const std::vector<PlayerInfo>& players);
// };
