#ifndef MAP_GRAPH_HPP
#define MAP_GRAPH_HPP

#include <set>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "shared/player_types.hpp"
#include "shared/ticket_inventory.hpp"

/**
 * @class MapGraph
 * @brief In-memory representation of the current Scotland Yard map.
 *
 * Loads the Swiss or Original graph from assets on demand and exposes adjacency data for move validation.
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
    /// Number of nodes in the currently loaded map (0 if load failed).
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

    /**
     * @brief Selects map edition and loads the corresponding asset.
     *
     * Attempts a small set of relative paths; clears connections and resets num_nodes on failure.
     */
    void set_GameEdition(GameEdition selectedGameEdition);

    /**
     * @brief Returns the currently active game edition.
     */
    GameEdition get_GameEdition();


private:
    std::set<int> starting_candidates_{95, 44, 43, 54, 79, 102, 56, 36, 14, 88, 47, 52};
    std::vector<std::vector<Connection>> connections_;
    GameEdition selectedGameEdition_;
};

#endif // MAP_GRAPH_HPP
