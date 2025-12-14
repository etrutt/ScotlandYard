#pragma once
#include <string>

/**
 * @class ConnectionFrame
 * @brief Manages state and draws the ImGui dialog for server connection.
 */
class ConnectionFrame {
public:
    /**
     * @brief Constructor: Initializes default values for the input buffers.
     * @param parent (This is ignored in ImGui, kept for compatibility with old new ConnectionFrame(this))
     */
    explicit ConnectionFrame();

    /**
     * @brief Draws the entire connection dialog window using ImGui calls.
     *
     * This function is called every frame by the main application loop.
     */
    void Draw();

    /**
     * @brief Checks if the 'Connect' button was clicked in the last frame.
     * @return true if the connection should be attempted.
     */
    bool shouldAttemptConnect() const;

    /**
     * @brief Resets the internal flag after the connection attempt is processed.
     */
    void resetConnectFlag();

    /**
     * @brief returns typed in Server Address in ConnectionFrame
     */
    std::string getServerAddress() const { return serverAddressBuffer_; }


    /**
     * @brief returns typed in Port in ConnectionFrame
     */
    std::string getPort() const { return portBuffer_; }


    /**
     * @brief returns typed in Player Name in ConnectionFrame
     */
    std::string getPlayerName() const { return playerNameBuffer_; }

private:
    std::string serverAddressBuffer_;
    std::string portBuffer_;
    std::string playerNameBuffer_;

    // Internal flag to signal the main loop to change to LobbyFrame
    bool connectAttemptPending_ = false;

    /**
     * @brief Sets flags on user input via the button, indicating the transition to LobbyFrame
     */
    void OnConnectButtonClicked();
};
