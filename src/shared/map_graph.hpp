#ifndef MAP_GRAPH_HPP
#define MAP_GRAPH_HPP

#include <string>
#include <utility>
#include <vector>

#include "player_types.hpp"
#include "shared/tickets.hpp"

/**
 * @brief Represents a connection between two map nodes with its transport type.
 */
struct MapEdge {
    int from = -1;
    int to = -1;
    TicketType transport = TicketType::Bus;
};

/**
 * @brief Placeholder graph definition for the Scotland Yard map.
 */
class MapGraph {
public:
    MapGraph();
    ~MapGraph() = default;
    int num_nodes;
    std::vector<MapEdge> edges;

    int assign_starting_position(PlayerRole role) const;
};

#endif // MAP_GRAPH_HPP
