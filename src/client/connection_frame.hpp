#ifndef CONNECTIONFRAME_HPP
#define CONNECTIONFRAME_HPP

#include <string>

// Forward-declare LobbyFrame as it's part of the flow, but not needed for the header
class LobbyFrame;

/**
 * @class ConnectionFrame
 * @brief Manages state and draws the ImGui dialog for server connection.
 *
 * This class replaces the wxFrame by holding the input buffers and providing
 * a Draw() method for the main ImGui loop.
 */
class ConnectionFrame {
public:
    /**
     * @brief Constructor: Initializes default values for the input buffers.
     * @param parent (This is ignored in ImGui, kept for compatibility with old new ConnectionFrame(this))
     */
    explicit ConnectionFrame(void *parent = nullptr);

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

    // --- Accessors ---
    // Note: The original wxString is replaced with std::string
    std::string getServerAddress() const { return serverAddressBuffer_; }
    std::string getPort() const { return portBuffer_; }
    std::string getPlayerName() const { return playerNameBuffer_; }

private:
    /**
     * @brief Generates a fun default player name to pre-fill the form.
     */

    // --- State Buffers ---
    // Replaces InputField* and wxButton*
    std::string serverAddressBuffer_;
    std::string portBuffer_;
    std::string playerNameBuffer_;

    // Internal flag to signal the main loop (replaces wxEvent)
    bool connectAttemptPending_ = false;

    /**
     * @brief Internal helper called by Draw() when the ImGui button is clicked.
     */
    void OnConnectButtonClicked();
};

/**
 * @class RaceConditionApp
 * @brief This class is no longer used in the ImGui version.
 *
 * The main() function in main.cpp replaces all wxApp functionality.
 */
// class RaceConditionApp : public wxApp { ... }; // This is now removed.

#endif // CONNECTIONFRAME_HPP
