#ifndef GAMESESSION_HPP
#define GAMESESSION_HPP

#include <memory>
#include <vector>

#include "server/chat_service.hpp"
#include "server/ticket_manager.hpp"
#include "server/turn_manager.hpp"
#include "shared/chat_entry.hpp"
#include "shared/game_state.hpp"
#include "shared/player_info.hpp"

/**
 * @class GameSession
 * @brief Owns in-progress game state and applies moves once a session starts.
 *
 * The constructor receives a snapshot of PlayerInfo records captured during the
 * lobby-to-game transition. Lobby data continues to live inside
 * PlayerDirectory, while GameSession maintains its own copy for turn logic and
 * synchronised state broadcasting.
 */
class GameSession {
public:
    explicit GameSession(std::vector<PlayerInfo> players);

    /**
     * @brief Initializes the game state and assigns roles/starting positions.
     */
    void start(GameEdition finalEdition);

    /**
     * @brief Returns the immutable shared snapshot for broadcasting.
     */
    const GameState &state() const;

    /**
     * @brief Applies a player's move and updates the authoritative models.
     * @param playerId Id of player submitting move
     * @param ticket TicketType used for travel
     * @param destination Destintation of travel
     * @param errorReason Captures reason for failure for broadcasting
     * @return true on success, false on failure
     */

    bool applyMove(int playerId, TicketType ticket, int destination, std::string *errorReason = nullptr);

    /**
     * @brief Prepares turn logic for a double move
     * @param playerId Id of player submitting move, has to be the one of Mr.X
     * @param errorReason Captures reason for failure for broadcasting
     * @return true on success, false on failure
     */
    bool doubleMove(int playerId, std::string *errorReason = nullptr);

    /**
     * @brief Synchronises a single player's location for the shared snapshot.
     */
    void updatePlayerPosition(int playerId, int destination);

    /**
     * @brief Advances to the next player's turn and updates reveal state.
     * @param helpMessage Captures if a reveal round is activated for broadcasting
     */
    void endTurn(std::string *helpMessage = nullptr);

    /**
     * @brief Records a chat message originating from the given player.
     */
    void processChatMessage(int playerId, const std::string &message);

    /**
     * @brief Returns the read-only chat log for broadcasting.
     */
    const std::vector<ChatEntry> &chatLog() const;

    /**
     * @brief Evaluates the current game state for potential winners.
     */
    void checkWinCondition();

    /**
     * @brief Access to helpers that enforce rules (mainly used for tests today).
     */
    TurnManager &turnManager() { return turnManager_; }
    TicketManager &ticketManager() { return ticketManager_; }
    ChatService &chatService() { return chatService_; }
    const ChatService &chatService() const { return chatService_; }

    /**
     * @brief Removes a player from the active game (used on disconnects).
     */
    bool removePlayer(int playerId);

private:
    PlayerInfo *findPlayer(int playerId);
    bool detectiveHasMoves(const PlayerInfo &player) const;
    bool anyDetectiveCanMove() const;
    void skipStuckDetectives();
    void syncSharedPlayers(bool forceReveal);
    void recordTravel(int playerId, TicketType ticket, int destination, bool revealed);

    std::vector<PlayerInfo> players_;
    ChatService chatService_;
    GameState state_;
    MapGraph map_;
    TurnManager turnManager_;
    TicketManager ticketManager_;

    void setGameOver(GameOver result, const std::string &reason);
};

#endif // GAMESESSION_HPP
