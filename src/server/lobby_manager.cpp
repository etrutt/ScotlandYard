#include "server/lobby_manager.hpp"

#include <algorithm>
#include <utility>

LobbyManager::LobbyManager(PlayerDirectory &directory) : directory_(directory) {}

PlayerInfo LobbyManager::registerPlayer(int playerId, const std::string &name,
                                        std::shared_ptr<sockpp::tcp_socket> socket) {
    return directory_.registerPlayer(playerId, name, std::move(socket));
}

std::optional<LobbyManager::PlayerConnection> LobbyManager::removePlayer(int playerId) {
    return directory_.removePlayer(playerId);
}

bool LobbyManager::setPlayerState(int playerId, PlayerState state) {
    if (!directory_.socketFor(playerId)) {
        return false;
    }
    return directory_.updateState(playerId, state);
}

bool LobbyManager::setPlayerRole(int playerId, PlayerRole role) {
    auto playerInfo = directory_.getPlayer(playerId);
    if (!playerInfo.has_value()) {
        return false;
    }
    if (playerInfo->state != PlayerState::Lobby && playerInfo->state != PlayerState::Ready) {
        return false;
    }

    return directory_.updateRole(playerId, role);
}

bool LobbyManager::areAllPlayersReady() const {
    auto connections = directory_.snapshotConnections(); // Capture sockets once to coordinate with player data.
    auto infos = directory_.snapshot(connectionIds(connections)); // Query directory with the same ordering.
    if (infos.size() < 2 || infos.size() != connections.size() || infos.size() > 6) {
        return false;
    }
    return std::all_of(infos.begin(), infos.end(),
                       [](const PlayerInfo &info) { return info.state == PlayerState::Ready; });
}

bool LobbyManager::hasPlayers() const { return directory_.size() > 0; }

std::shared_ptr<sockpp::tcp_socket> LobbyManager::socketFor(int playerId) const {
    return directory_.socketFor(playerId);
}

std::optional<PlayerInfo> LobbyManager::getPlayerInfo(int playerId) const { return directory_.getPlayer(playerId); }

std::vector<LobbyManager::PlayerConnection> LobbyManager::snapshotConnections() const {
    return directory_.snapshotConnections();
}

std::vector<PlayerInfo> LobbyManager::snapshotPlayerInfos() const {
    auto connections = directory_.snapshotConnections(); // Keep socket snapshot and info snapshot aligned.
    return directory_.snapshot(connectionIds(connections));
}

std::vector<std::shared_ptr<sockpp::tcp_socket>> LobbyManager::socketsForState(PlayerState state) const {
    auto connections = directory_.snapshotConnections();
    auto infos = directory_.snapshot(connectionIds(connections));

    std::vector<std::shared_ptr<sockpp::tcp_socket>> sockets;
    const std::size_t count = std::min(connections.size(), infos.size());
    sockets.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        if (infos[i].state == state) {
            sockets.push_back(connections[i].socket);
        }
    }
    return sockets;
}

void LobbyManager::setAllPlayersState(PlayerState state) {
    auto connections = directory_.snapshotConnections(); // State updates follow the same snapshot to avoid drift.
    directory_.setAllPlayersState(connectionIds(connections), state);
}

std::vector<LobbyManager::PlayerConnection> LobbyManager::releaseAllPlayers() { return directory_.releaseAllPlayers(); }

std::vector<int> LobbyManager::connectionIds(const std::vector<PlayerConnection> &connections) {
    std::vector<int> ids;
    ids.reserve(connections.size());
    for (const auto &connection: connections) {
        ids.push_back(connection.playerId); // Preserve ordering to keep sockets and player infos aligned.
    }
    return ids;
}
