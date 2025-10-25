#include "server/lobby_manager.hpp"

#include <algorithm>
#include <mutex>
#include <utility>

LobbyManager::LobbyManager(PlayerDirectory &directory) : directory_(directory) {}

PlayerInfo LobbyManager::registerPlayer(int playerId, const std::string &name,
                                        std::shared_ptr<sockpp::tcp_socket> socket) {
    PlayerInfo info = directory_.createPlayer(playerId, name);
    addPlayerConnection(playerId, std::move(socket));
    return info;
}

void LobbyManager::addPlayerConnection(int playerId, std::shared_ptr<sockpp::tcp_socket> socket) {
    PlayerConnection connection;
    connection.playerId = playerId;
    connection.socket = std::move(socket);
    std::lock_guard<std::mutex> lock(playersMutex_);
    players_[playerId] = std::move(connection);
}

std::optional<LobbyManager::PlayerConnection> LobbyManager::removePlayer(int playerId) {
    std::shared_ptr<sockpp::tcp_socket> socket;
    {
        std::lock_guard<std::mutex> lock(playersMutex_);
        auto it = players_.find(playerId);
        if (it == players_.end()) {
            return std::nullopt;
        }
        socket = std::move(it->second.socket);
        players_.erase(it);
    }

    directory_.removePlayer(playerId);
    return PlayerConnection{playerId, std::move(socket)};
}

bool LobbyManager::setPlayerState(int playerId, PlayerState state) {
    if (!containsPlayer(playerId)) {
        return false;
    }
    return directory_.updateState(playerId, state);
}

bool LobbyManager::setPlayerRole(int playerId, PlayerRole role) {
    if (!containsPlayer(playerId)) {
        return false;
    }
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
    auto connections = snapshotConnections();
    std::vector<int> ids;
    ids.reserve(connections.size());
    for (const auto &connection: connections) {
        ids.push_back(connection.playerId);
    }
    auto infos = directory_.snapshot(ids);
    if (infos.size() < 2 || infos.size() != connections.size() || infos.size() > 6) {
        return false;
    }
    return std::ranges::all_of(infos, [](const PlayerInfo &info) { return info.state == PlayerState::Ready; });
}

bool LobbyManager::hasPlayers() const {
    std::lock_guard<std::mutex> lock(playersMutex_);
    return !players_.empty();
}

std::shared_ptr<sockpp::tcp_socket> LobbyManager::socketFor(int playerId) const {
    std::lock_guard<std::mutex> lock(playersMutex_);
    auto it = players_.find(playerId);
    if (it == players_.end()) {
        return nullptr;
    }
    return it->second.socket;
}

std::optional<PlayerInfo> LobbyManager::getPlayerInfo(int playerId) const { return directory_.getPlayer(playerId); }

std::vector<LobbyManager::PlayerConnection> LobbyManager::snapshotConnections() const {
    std::lock_guard<std::mutex> lock(playersMutex_);
    std::vector<PlayerConnection> snapshot;
    snapshot.reserve(players_.size());
    for (const auto &[id, connection]: players_) {
        snapshot.push_back(PlayerConnection{id, connection.socket});
    }
    return snapshot;
}

std::vector<PlayerInfo> LobbyManager::snapshotPlayerInfos() const {
    auto connections = snapshotConnections();
    std::vector<int> ids;
    ids.reserve(connections.size());
    for (const auto &connection: connections) {
        ids.push_back(connection.playerId);
    }
    return directory_.snapshot(ids);
}

void LobbyManager::setAllPlayersState(PlayerState state) {
    auto connections = snapshotConnections();
    std::vector<int> ids;
    ids.reserve(connections.size());
    for (const auto &connection: connections) {
        ids.push_back(connection.playerId);
    }
    directory_.setPlayersState(ids, state);
}

std::vector<LobbyManager::PlayerConnection> LobbyManager::releaseAllPlayers() {
    std::vector<PlayerConnection> connections;
    {
        std::lock_guard<std::mutex> lock(playersMutex_);
        connections.reserve(players_.size());
        for (auto &[id, connection]: players_) {
            connections.push_back(PlayerConnection{id, std::move(connection.socket)});
        }
        players_.clear();
    }

    for (const auto &connection: connections) {
        directory_.removePlayer(connection.playerId);
    }

    return connections;
}

bool LobbyManager::containsPlayer(int playerId) const {
    std::lock_guard<std::mutex> lock(playersMutex_);
    return players_.find(playerId) != players_.end();
}
