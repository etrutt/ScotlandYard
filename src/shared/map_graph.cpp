#include "shared/map_graph.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <iostream>
#include <optional>

namespace {

    std::optional<TicketType> ticketTypeFromToken(std::string token) {
        std::transform(token.begin(), token.end(), token.begin(), [](unsigned char ch) { return std::tolower(ch); });

        if (token == "bus")
            return TicketType::Bus;
        if (token == "s_bahn")
            return TicketType::S_Bahn;
        if (token == "ic")
            return TicketType::Intercity;
        if (token == "halbtax")
            return TicketType::Halbtax;
        if (token == "ga")
            return TicketType::Generalabonnement;

        return std::nullopt;
    }

} // namespace

MapGraph::MapGraph(){

    set_GameEdition(GameEdition::SWISS);



}

bool MapGraph::loadFromFile(const std::string &path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        connections_.clear();
        num_nodes = 0;
        return false;
    }

    int expectedNodes = 0;
    int expectedEdges = 0;
    if (!(file >> expectedNodes >> expectedEdges)) {
        connections_.clear();
        num_nodes = 0;
        return false;
    }

    if (expectedNodes <= 0) {
        connections_.clear();
        num_nodes = 0;
        return false;
    }

    num_nodes = expectedNodes;
    connections_.assign(static_cast<std::size_t>(num_nodes) + 1, {});

    int from = 0;
    int to = 0;
    std::string token;
    while (file >> from >> to >> token) {
        if (from < 0 || from > num_nodes || to < 0 || to > num_nodes) {
            continue;
        }

        auto ticket = ticketTypeFromToken(token);
        if (!ticket.has_value()) {
            continue;
        }

        Connection forward{to, *ticket};
        Connection reverse{from, *ticket};

        connections_[static_cast<std::size_t>(from)].push_back(forward);
        connections_[static_cast<std::size_t>(to)].push_back(reverse);
    }

    return true;
}

int MapGraph::assign_starting_position(PlayerRole role, int &detective_idx) const {
    switch (role) {
        case PlayerRole::MisterX:
            return 82;
        case PlayerRole::Detective:
            return detective_starting_positions_[detective_idx++];
        case PlayerRole::None:
        default:
            return -1;
    }
}

std::vector<MapGraph::Connection> MapGraph::getConnections(int location) const {
    if (location < 0 || static_cast<std::size_t>(location) >= connections_.size()) {
        return {};
    }
    return connections_[static_cast<std::size_t>(location)];
}

void MapGraph::set_GameEdition(GameEdition selectedGameEdition) {
    selectedGameEdition_ = selectedGameEdition;

    // 1. Create a simple list of paths to check based on the edition
    std::vector<std::string> pathsToTry;

    if (selectedGameEdition_ == GameEdition::SWISS) {
        pathsToTry = {
            "assets/swissmap.txt",
            "../assets/swissmap.txt",
            "../../assets/swissmap.txt"
        };
    } else {
        pathsToTry = {
            "assets/scotmap.txt",
            "../assets/scotmap.txt",
            "../../assets/scotmap.txt"
        };
    }

    // 2. Loop through the list comfortably
    bool loaded = false;
    for (const std::string& path : pathsToTry) {
        if (loadFromFile(path)) {
            loaded = true;
            std::cout << "MapGraph: Loaded map from " << path << std::endl;
            break; // Stop looking once we find it
        }
    }

    // 3. Handle failure
    if (!loaded) {
        std::cerr << "MapGraph: Failed to load map data." << std::endl;
        connections_.clear();
        num_nodes = 0;
    }
}

GameEdition MapGraph::get_GameEdition(){
    return selectedGameEdition_;
}
