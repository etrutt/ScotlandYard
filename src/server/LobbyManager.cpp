#include "server/LobbyManager.hpp"

#include <algorithm>
#include <mutex>
#include <utility>

void LobbyManager::addPlayer(std::shared_ptr<PlayerInfo> playerInfo, std::shared_ptr<sockpp::tcp_socket> socket) {
    PlayerSession session;
    session.socket = std::move(socket);
    session.info = std::move(playerInfo);
    if (session.info) {
        session.info->state = PlayerState::Lobby;
        session.info->role = PlayerRole::None;
    }

    std::lock_guard<std::mutex> lock(playersMutex_);
    if (session.info) {
        players_[session.info->id] = std::move(session);
    }
}

std::optional<LobbyManager::PlayerSession> LobbyManager::removePlayer(int playerId) {
    std::lock_guard<std::mutex> lock(playersMutex_);
    auto it = players_.find(playerId);
    if (it == players_.end()) {
        return std::nullopt;
    }

    auto session = std::move(it->second);
    players_.erase(it);
    return session;
}

bool LobbyManager::setPlayerState(int playerId, PlayerState state) {
    std::lock_guard<std::mutex> lock(playersMutex_);
    auto it = players_.find(playerId);
    if (it == players_.end()) {
        return false;
    }
    if (!it->second.info) {
        return false;
    }
    it->second.info->state = state;
    return true;
}

bool LobbyManager::setPlayerRole(int playerId, PlayerRole role) {
    std::lock_guard<std::mutex> lock(playersMutex_);
    auto it = players_.find(playerId);
    if (it == players_.end()) {
        return false;
    }

    if (!it->second.info) {
        return false;
    }

    if (it->second.info->state != PlayerState::Lobby && it->second.info->state != PlayerState::Ready) {
        return false;
    }

    it->second.info->role = role;
    return true;
}

bool LobbyManager::areAllPlayersReady() const {
    std::lock_guard<std::mutex> lock(playersMutex_);
    if (players_.empty()) {
        return false;
    }
    return std::all_of(players_.begin(), players_.end(),
                       [](const auto &entry) {
                           return entry.second.info && entry.second.info->state == PlayerState::Ready;
                       });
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

std::vector<std::shared_ptr<PlayerInfo>> LobbyManager::snapshotPlayerInfos() const {
    std::lock_guard<std::mutex> lock(playersMutex_);
    std::vector<std::shared_ptr<PlayerInfo>> snapshot;
    snapshot.reserve(players_.size());
    for (const auto &entry: players_) {
        snapshot.push_back(entry.second.info);
    }
    return snapshot;
}

std::vector<std::shared_ptr<sockpp::tcp_socket>> LobbyManager::snapshotPlayerSockets() const {
    std::lock_guard<std::mutex> lock(playersMutex_);
    std::vector<std::shared_ptr<sockpp::tcp_socket>> sockets;
    sockets.reserve(players_.size());
    for (const auto &entry: players_) {
        sockets.push_back(entry.second.socket);
    }
    return sockets;
}

void LobbyManager::setAllPlayersState(PlayerState state) {
    std::lock_guard<std::mutex> lock(playersMutex_);
    for (auto &[id, session]: players_) {
        if (session.info) {
            session.info->state = state;
        }
    }
}

std::vector<LobbyManager::PlayerSession> LobbyManager::releaseAllPlayers() {
    std::lock_guard<std::mutex> lock(playersMutex_);
    std::vector<PlayerSession> sessions;
    sessions.reserve(players_.size());
    for (auto &entry: players_) {
        sessions.push_back(std::move(entry.second));
    }
    players_.clear();
    return sessions;
}
