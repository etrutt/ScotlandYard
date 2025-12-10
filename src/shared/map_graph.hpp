#ifndef MAP_GRAPH_HPP
#define MAP_GRAPH_HPP

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "shared/player_types.hpp"
#include "shared/ticket_inventory.hpp"

/**
 * @class MapGraph
 * @brief Minimal placeholder representation of the Scotland Yard map.
 *
 * The production project will replace this with a real map loader; for now it exposes a synthetic graph that keeps the
 * rest of the gameplay code testable.
 *
 */


/**
 * @brief Flag for chosen Game Edition, swiss edition or original game.
 *
 *
 */
enum class GameEdition{
    SWISS,
    ORIGINAL
};


class MapGraph {
public:
    MapGraph();
    ~MapGraph() = default;
    int num_nodes = 0;

    /**
     * @brief Loads the graph from an edge-list file on disk.
     */
    bool loadFromFile(const std::string &path);

    /**
     * @struct Connection
     * @brief Edge definition containing a destination and required ticket.
     */
    struct Connection {
        int destination = -1;
        TicketType via = TicketType::Bus;

        NLOHMANN_DEFINE_TYPE_INTRUSIVE(Connection, destination, via)
    };

    /**
     * @brief Returns the placeholder starting node for the requested role.
     *
     * Keeps Mister X and detectives from overlapping at the very beginning.
     */
    int assign_starting_position(PlayerRole role, int &detective_idx) const;

    /**
     * @brief Returns all possible connections from the provided location.
     *
     * Used to validate moves server-side and populate UI hints client-side.
     */
    std::vector<Connection> getConnections(int location) const;
    void set_GameEdition(GameEdition selectedGameEdition);
    GameEdition get_GameEdition();


private:
    std::vector<int> detective_starting_positions_{41, 46, 124, 142};
    std::vector<std::vector<Connection>> connections_;
    GameEdition selectedGameEdition_;
};

#endif // MAP_GRAPH_HPP
