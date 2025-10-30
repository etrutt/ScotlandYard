#include "server/player_directory.hpp"

#include <utility>

int PlayerDirectory::size() const {
    std::lock_guard<std::mutex> lock(playersMutex_);
    return static_cast<int>(players_.size());
}

PlayerInfo PlayerDirectory::registerPlayer(int playerId, const std::string &name,
                                           std::shared_ptr<sockpp::tcp_socket> socket) {
    PlayerInfo info;
    info.id = playerId;
    info.name = name;
    info.state = PlayerState::Lobby;
    info.role = PlayerRole::None;
    info.position = 0;

    PlayerRecord record{info, std::move(socket)};

    std::lock_guard<std::mutex> lock(playersMutex_);
    players_[playerId] = std::move(record);
    return info;
}

std::optional<PlayerInfo> PlayerDirectory::getPlayer(int playerId) const {
    std::lock_guard<std::mutex> lock(playersMutex_);
    auto it = players_.find(playerId);
    if (it == players_.end()) {
        return std::nullopt;
    }
    return it->second.info;
}

std::shared_ptr<sockpp::tcp_socket> PlayerDirectory::socketFor(int playerId) const {
    std::lock_guard<std::mutex> lock(playersMutex_);
    auto it = players_.find(playerId);
    if (it == players_.end()) {
        return nullptr;
    }
    return it->second.socket;
}

std::optional<PlayerDirectory::PlayerConnection> PlayerDirectory::removePlayer(int playerId) {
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
    return PlayerConnection{playerId, std::move(socket)};
}

bool PlayerDirectory::updateState(int playerId, PlayerState state) {
    std::lock_guard<std::mutex> lock(playersMutex_);
    auto it = players_.find(playerId);
    if (it == players_.end()) {
        return false;
    }
    it->second.info.state = state;
    return true;
}


bool PlayerDirectory::updateRole(int playerId, PlayerRole role) {
    std::lock_guard<std::mutex> lock(playersMutex_);
    auto it = players_.find(playerId);
    if (it == players_.end()) {
        return false;
    }
    it->second.info.role = role;
    return true;
}

void PlayerDirectory::setAllPlayersState(const std::vector<int> &playerIds, PlayerState state) {
    std::lock_guard<std::mutex> lock(playersMutex_);
    for (int playerId: playerIds) {
        auto it = players_.find(playerId);
        if (it != players_.end()) {
            it->second.info.state = state;
        }
    }
}
std::vector<PlayerInfo> PlayerDirectory::snapshot(const std::vector<int> &playerIds) const {
    std::vector<PlayerInfo> snapshot;
    snapshot.reserve(playerIds.size());
    std::lock_guard<std::mutex> lock(playersMutex_);
    for (int playerId: playerIds) {
        auto it = players_.find(playerId);
        if (it != players_.end()) {
            snapshot.push_back(it->second.info); // Produce copies so callers stay decoupled from locks.
        }
    }
    return snapshot;
}

std::vector<PlayerDirectory::PlayerConnection> PlayerDirectory::snapshotConnections() const {
    std::vector<PlayerConnection> snapshot;
    std::lock_guard<std::mutex> lock(playersMutex_);
    snapshot.reserve(players_.size());
    for (const auto &[id, record]: players_) {
        snapshot.push_back(PlayerConnection{id, record.socket}); // Share sockets without exposing internal map.
    }
    return snapshot;
}

std::vector<PlayerDirectory::PlayerConnection> PlayerDirectory::releaseAllPlayers() {
    std::vector<PlayerConnection> connections;
    {
        std::lock_guard<std::mutex> lock(playersMutex_);
        connections.reserve(players_.size());
        for (auto &[id, record]: players_) {
            connections.push_back(
                    PlayerConnection{id, std::move(record.socket)}); // Move sockets out for orderly shutdown.
        }
        players_.clear();
    }
    return connections;
}
