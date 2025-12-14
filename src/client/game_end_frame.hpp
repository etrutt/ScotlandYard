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
    /**
     * @brief Constructor to initialize the game end frame
     * @param message Reason for game end
     * @param finalState Last game state that triggered an end
     * @param mapImagePath Path to the correct map
     * @param edition game edition to correctly load the nodes
     */
    GameEndFrame(const GameEndMessage &message, const GameState &finalState, const std::string &mapImagePath,
                 const GameEdition &edition, Client *client);

    /**
     * @brief Destructor. Cleans up the OpenGL texture.
     */
    ~GameEndFrame();

    /**
     * @brief Draws all ImGui windows for the log, the map and the ubbons.
     * Called every frame in the main loop.
     *
     * @param window_widht The current width of the main application window.
     * @param window_height The current height of the main application window.
     */
    void Draw(int window_width, int window_height);

    /**
     * @brief Getter function to acces bool shouldClose
     */
    bool shouldClose() const { return shouldClose_; }

private:
    /**
     * @brief Loads the specified image file into an OpenGL texture.
     * @param path Filepath to the image.
     * @return true on success, false on failure.
     */
    bool loadMapTexture(const std::string &path);

    /**
     * @brief Generic helper to load any PNG into an OpenGL texture ID.
     * Does NOT modify member variables.
     * @param path Filepath to the image.
     * @return GLuint texture ID (0 if failed).
     */
    GLuint loadTextureFromFile(const std::string &path);

    /**
     * @brief Maps a node from the original map to a scaled down version.
     * @param nodeId Index of the node to be scaled.
     * @param scale scaling factor for the image and nodes.
     * @return Location of node scaled to the desired size.
     */
    ImVec2 nodeToScreen(int nodeId, float scale, const ImVec2 &origin) const;

    /**
     * @brief Draws the route taken by Mr.X during the game.
     */
    void drawRouteOverlay(ImDrawList *draw_list, float scale, const ImVec2 &origin);

    /**
     * @brief Handles all inputs by the user.
     */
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
