#ifndef MAP_GRAPH_HPP
#define MAP_GRAPH_HPP

#include <vector>

#include <nlohmann/json.hpp>

#include "shared/player_types.hpp"
#include "shared/ticket_inventory.hpp"


/**
 * @brief Placeholder graph definition for the Scotland Yard map.
 */
class MapGraph {
public:
    MapGraph();
    ~MapGraph() = default;
    int num_nodes;
    std::vector<std::vector<int>> adj_matrix;

    /**
     * @brief Connection descriptor used when exposing adjacency information.
     */
    struct Connection {
        int destination = -1;
        TicketType via = TicketType::Bus;

        NLOHMANN_DEFINE_TYPE_INTRUSIVE(Connection, destination, via)
    };

    /**
     * @brief Returns the placeholder starting node for the requested role.
     */
    int assign_starting_position(PlayerRole role) const;

    /**
     * @brief Returns all possible connections from the provided location.
     */
    std::vector<Connection> getConnections(int location) const;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(MapGraph, num_nodes, adj_matrix)
};

#endif // MAP_GRAPH_HPP
