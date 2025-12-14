#pragma once
#include <imgui.h> // Required for ImVec2
#include <string>
#include <vector>
// Define the struct here so both MainFrame and the data file know what a 'Node' is
struct Node {
    ImVec2 pos;
    int index = -1;
    bool marked = false;
    std::string name = "";
};

/**
 * @brief Returns static node definitions for the Swiss edition map.
 *
 * Coordinates are in ImGui window space matching the bundled Swiss background image.
 */
std::vector<Node> GetSwitzerlandMapNodes();

/**
 * @brief Returns static node definitions for the Original (London) map.
 *
 * Coordinates align with the original map background used in the client.
 */
std::vector<Node> GetOriginalMapNodes();
