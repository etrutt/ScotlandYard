#ifndef MAP_GRAPH_HPP
#define MAP_GRAPH_HPP

#include <string>
#include <vector>
#include <set>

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
enum class GameEdition { SWISS, ORIGINAL };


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
     * @brief Returns the random starting node.
     *
     * Keeps players well distributed and avoid overlapping starting positions at the very beginning.
     */
    int assign_starting_position();

    /**
     * @brief Returns all possible connections from the provided location.
     *
     * Used to validate moves server-side and populate UI hints client-side.
     */
    std::vector<Connection> getConnections(int location) const;
    void set_GameEdition(GameEdition selectedGameEdition);
    GameEdition get_GameEdition();


private:
    std::set<int> starting_candidates_{95, 44, 43, 54, 79, 102, 56, 36, 14, 88, 47, 52};
    std::vector<std::vector<Connection>> connections_;
    GameEdition selectedGameEdition_;
};

#endif // MAP_GRAPH_HPP
