#include "shared/map_graph.hpp"

MapGraph::MapGraph() : num_nodes(0) {
    // load matrix map from file
}

int MapGraph::assign_starting_position(PlayerRole role) const {
    switch (role) {
        case PlayerRole::MisterX:
            return 0;
        case PlayerRole::Detective:
            return 1;
        case PlayerRole::None:
        default:
            return -1;
    }
}

std::vector<MapGraph::Connection> MapGraph::getConnections(int location) const {
    (void) location;
    return {};
}
