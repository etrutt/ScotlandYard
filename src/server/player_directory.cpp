#include "server/player_directory.hpp"

#include <algorithm>

int PlayerDirectory::size() const { return players_.size(); }

PlayerInfo PlayerDirectory::createPlayer(int playerId, const std::string &name) {
    PlayerInfo info;
    info.id = playerId;
    info.name = name;
    info.state = PlayerState::Lobby;
    info.role = PlayerRole::None;
    info.position = 0;

    std::lock_guard<std::mutex> lock(playersMutex_);
    players_[playerId] = info;
    return info;
}

void PlayerDirectory::removePlayer(int playerId) {
    std::lock_guard<std::mutex> lock(playersMutex_);
    players_.erase(playerId);
}

std::optional<PlayerInfo> PlayerDirectory::getPlayer(int playerId) const { return findPlayer(playerId); }

bool PlayerDirectory::updateState(int playerId, PlayerState state) {
    std::lock_guard<std::mutex> lock(playersMutex_);
    auto it = players_.find(playerId);
    if (it == players_.end()) {
        return false;
    }
    it->second.state = state;
    return true;
}

bool PlayerDirectory::updateRole(int playerId, PlayerRole role) {
    std::lock_guard<std::mutex> lock(playersMutex_);
    auto it = players_.find(playerId);
    if (it == players_.end()) {
        return false;
    }
    it->second.role = role;
    return true;
}

void PlayerDirectory::setPlayersState(const std::vector<int> &playerIds, PlayerState state) {
    std::lock_guard<std::mutex> lock(playersMutex_);
    for (int playerId: playerIds) {
        auto it = players_.find(playerId);
        if (it != players_.end()) {
            it->second.state = state;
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
            snapshot.push_back(it->second);
        }
    }
    return snapshot;
}

std::optional<PlayerInfo> PlayerDirectory::findPlayer(int playerId) const {
    std::lock_guard<std::mutex> lock(playersMutex_);
    auto it = players_.find(playerId);
    if (it == players_.end()) {
        return std::nullopt;
    }
    return it->second;
}
