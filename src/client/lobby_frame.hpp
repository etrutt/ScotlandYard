#pragma once
#include <mutex>
#include <string>
#include <vector>

#include <SDL.h>
#include <SDL_opengl.h>

#include "client.hpp"
#include "shared/game_state.hpp"
#include "shared/player_info.hpp"

/**
 * @class LobbyFrame
 * @brief Manages the lobby state and draws the ImGui interface for the lobby.
 */
class LobbyFrame {
public:
    /**
     * @brief Constructor to initialize the lobby state.
     */
    LobbyFrame(Client *client);

    /**
     * @brief Draws the entire lobby window using ImGui calls.
     *
     * This function is called every frame in the main application loop.
     */
    void Draw();

    /**
     * @brief Checks if a game start notification was received.
     * * If true, it retrieves the initial GameState and resets the internal flag.
     * @param outGameState Reference to hold the GameState data.
     * @return true if a game start signal was pending, false otherwise.
     */
    bool checkGameStart(GameState &outGameState);

    /**
     * @enum RolePreference
     * @brief Used to track the selected role preference index in the UI.
     */
    enum class RolePreference {
        // These map to the indices used to select roles in allPlayerRoles
        ANY = 0, // Corresponds to PlayerRole::NONE if you use a specific array index
        MISTERX = 1, // Corresponds to PlayerRole::MisterX (based on common game roles)
        DETECTIVE = 2 // Corresponds to PlayerRole::Detective
    };

private:
    Client *client_ = nullptr;

    // --- State for Drawing UI ---
    RolePreference selectedRolePreference_ = RolePreference::ANY;
    bool isReady_ = false;
    bool isHost_ = false;


    /**
     * @brief Loads images and surface to draw on
     */
    void LoadLobbyImage();

    std::mutex updateMutex_;
    std::vector<std::string> pendingUpdates_; // Raw JSON strings queued by the client thread
    GameState initialGameState_;
    bool shouldStartGame_ = false;


    // loading picture
    GLuint lobbyImageTex_ = 0;
    int lobbyImageWidth_ = 0;
    int lobbyImageHeight_ = 0;
    bool lobbyImageLoaded_ = false;


    // --- Internal Logic Methods ---

    /**
     * @brief Handles any incoming messages from the server.
     */
    void ProcessServerUpdates();

    /**
     * @brief Updates local state from incoming server list
     */
    void UpdateStateFromPlayerList(const std::vector<PlayerInfo> &list);

    /**
     * @brief Handles toggling on button click
     */
    void HandleReadyToggle();

    /**
     * @brief Starts the game on button click
     */
    void HandleStartGame();

    /**
     * @brief Sets preference on button click
     */
    void HandleSetRolePreference();
};
