#pragma once
#include <vector>
#include <imgui.h> // Required for ImVec2

// Define the struct here so both MainFrame and the data file know what a 'Node' is
struct Node {
    ImVec2 pos;
    int index = -1;
    bool marked = false;
};

// Declare a function to retrieve the data
std::vector<Node> GetSwitzerlandMapNodes();
