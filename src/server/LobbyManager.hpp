#ifndef LOBBYMANAGER_HPP
#define LOBBYMANAGER_HPP

#include <memory>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <vector>

#include <sockpp/tcp_socket.h>

#include "shared/player_info.hpp"

/**
 * @class LobbyManager
 * @brief Skeleton for managing lobby state prior to a game session.
 */
class LobbyManager {
public:
    struct PlayerSession {
        std::shared_ptr<sockpp::tcp_socket> socket;
        std::shared_ptr<PlayerInfo> info;
    };

    void addPlayer(std::shared_ptr<PlayerInfo> playerInfo, std::shared_ptr<sockpp::tcp_socket> socket);
    std::optional<PlayerSession> removePlayer(int playerId);

    bool setPlayerState(int playerId, PlayerState state);
    bool setPlayerRole(int playerId, PlayerRole role);

    bool areAllPlayersReady() const;
    bool hasPlayers() const;

    std::shared_ptr<sockpp::tcp_socket> socketFor(int playerId) const;

    std::vector<std::shared_ptr<PlayerInfo>> snapshotPlayerInfos() const;
    std::vector<std::shared_ptr<sockpp::tcp_socket>> snapshotPlayerSockets() const;

    void setAllPlayersState(PlayerState state);
    std::vector<PlayerSession> releaseAllPlayers();

private:
    mutable std::mutex playersMutex_;
    std::unordered_map<int, PlayerSession> players_;
};

#endif // LOBBYMANAGER_HPP
