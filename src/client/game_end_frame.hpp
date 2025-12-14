#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "client/client.hpp"
#include "map_data.hpp"
#include "shared/game_state.hpp"
#include "shared/messages.hpp"
#include "style.hpp"

#include "imgui.h"


// Forward declare to avoid pulling in GL headers here
typedef unsigned int GLuint;

/**
 * @class GameEndFrame
 * @brief Renders the recap screen after the server ends a game session.
 *
 * Shows the winner, Mr. X's travel log, and a map overlay of his route.
 * Provides prev/next controls to step through rounds and a close button
 * to return to the lobby.
 */
class GameEndFrame {
public:
    GameEndFrame(const GameEndMessage &message, const GameState &finalState, const std::string &mapImagePath,
                 const GameEdition &edition, Client *client);
    ~GameEndFrame();

    void Draw(int window_width, int window_height);

    bool shouldClose() const { return shouldClose_; }

private:
    bool loadMapTexture(const std::string &path);
    GLuint loadTextureFromFile(const std::string &path);

    ImVec2 nodeToScreen(int nodeId, float scale, const ImVec2 &origin) const;
    void drawRouteOverlay(ImDrawList *draw_list, float scale, const ImVec2 &origin);
    void handleMapControls(float viewWidth, float viewHeight, float baseScale, const ImVec2 &canvasOrigin);

    std::string winner_;
    std::string reason_;
    TravelLog history_;
    GameState finalState_;
    GameEdition edition_;

    Client *client_;

    // rendering helpers
    GLuint mapTexture_ = 0;
    int mapW_ = 0;
    int mapH_ = 0;

    std::map<std::string, GLuint> ticketTextures_;
    std::vector<Node> nodes_;
    std::map<int, Node> nodeById_;

    std::vector<TravelLogEntry> orderedEntries_;
    int currentStep_ = 0; // how many entries are shown (1..N)

    // map interaction state
    float zoom_ = 1.0f;
    ImVec2 origin_ = ImVec2(0, 0); // top-left of the map in local canvas space
    const float zoomSpeed_ = 0.2f;
    bool isPanning_ = false;
    ImVec2 panStartMouse_;
    ImVec2 panStartOrigin_;
    float lastViewW_ = 0.0f;
    float lastViewH_ = 0.0f;

    bool shouldClose_ = false;
};
