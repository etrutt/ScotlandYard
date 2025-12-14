#pragma once

#include <map>
#include <string>
#include <unordered_set>
#include <vector>
#include "client.hpp"
#include "imgui.h"
#include "map_data.hpp"
#include "shared/chat_entry.hpp"
#include "shared/game_state.hpp"
#include "style.hpp"

// We only need the type, so forward-declare GLuint
// to avoid including heavy OpenGL headers in our .hpp
typedef unsigned int GLuint;

class MainFrame {
public:
    /**
     * @brief Constructor.
     * @param image_path Path to the background map image.
     */
    MainFrame(const std::string &image_path, Client *client, GameEdition finalEdition);

    /**
     * @brief Destructor. Cleans up the OpenGL texture.
     */
    ~MainFrame();

    /**
     * @brief Draws all ImGui windows for the map and chat.
     * Call this every frame inside your main loop, after ImGui::NewFrame()
     * and before ImGui::Render().
     *
     * @param window_width The current width of the main application window.
     * @param window_height The current height of the main application window.
     */
    void Draw(int window_width, int window_height);


    /**
     * @brief Refreshes the game state used for rendering UI.
     */
    void updateGameState(const GameState &state);

    /**
     *@brief Appends newest message to internal buffer.
     */
    void updateMessages(const ChatEntry &entry);

    /**
     * @brief Updates cached game state snapshot for rendering.
     */
    void setLocalPlayerId(int id) { m_localPlayerId = id; }


private:
    // --- Private Methods ---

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
     * @brief Helper function for click detection.
     * @return true if the point is inside the circle's radius.
     */
    bool isPointInsideCircle(const ImVec2 &point, const ImVec2 &center, float radius) const;

    /**
     * @brief Handles all zoom and pan logic for the map.
     * Called by drawMapPanel().
     */
    void handleMapControls(float map_width, float map_height, double min_zoom);

    /**
     * @brief Draws the "Map" ImGui window.
     */
    void drawMapPanel(float map_width, float map_height, double min_zoom);

    /**
     * @brief Draws the "Chat" ImGui window.
     */
    void drawChatPanel(float chat_width, float chat_height, float chat_pos_x);


    /**
     * @brief Centers the map view on the local player's current node.
     */
    void centerMapOnPlayer(float map_width, float map_height);

    /**
     * @brief Draws the Counter for Tickets
     */
    void drawTicketCounterandLog(float counter_width, float counter_height, float counter_pos_x);

    /**
     * @brief Renders the local player's ticket inventory.
     */
    void drawOwnTickets(float map_width, float map_height);


    /**
     * @brief Renders the Mister X travel log panel.
     */
    void drawMrXTable(bool *p_open);
    // --- Private Member Variables ---

    Client *client_ = nullptr;
    // Map Texture
    GLuint m_textureID = 0;
    int m_image_w = 0;
    int m_image_h = 0;

    // Ticket Textures
    std::map<std::string, GLuint> m_ticket_textures;

    // Map State
    float m_zoom = 1.0f;
    ImVec2 m_origin = ImVec2(0, 0);
    const float m_zoom_speed = 0.2f;
    int m_last_w = 0;
    int m_last_h = 0;

    // Panning State
    bool m_is_panning = false;
    ImVec2 m_pan_start_mouse;
    ImVec2 m_pan_start_origin;

    // Node Data
    std::vector<Node> m_nodes;

    float m_base_node_radius = 10.0f;

    // Chat Data
    std::vector<ChatEntry> m_messages;
    std::optional<size_t> m_lastErrorIndex;
    std::optional<size_t> m_lastHelpIndex;
    char m_input_buf[256];

    GameState m_gameState;
    MapGraph m_map_;
    int m_localPlayerId = -1;

    std::optional<TicketType> m_selectedTicket;

    // helper for double move
    int doublemove_ = 0;
    bool m_showMrXLog = false;

    std::unordered_set<int> double_rounds = {};
    bool first_double_used = 0;
    bool second_double_used = 1;
};
