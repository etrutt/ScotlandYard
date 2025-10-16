#include "shared/map_graph.hpp"

MapGraph::MapGraph() : num_nodes(0) {}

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

