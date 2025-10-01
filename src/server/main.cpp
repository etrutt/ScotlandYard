#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "server/server.hpp"

// Function to print usage instructions for running the server
void printUsage(const char *programName) {
    std::cout << "Usage: " << programName << " <ServerAddress> <port>" << std::endl;
    std::cout << "  <ServerAddress>: Default server host address." << std::endl;
    std::cout << "  <port>: Port number the server listens on." << std::endl;
}

int main(int argc, char *argv[]) {
    // Ensure the correct number of command-line arguments is provided
    if (argc != 3) {
        printUsage(argv[0]); // Print usage instructions
        return EXIT_FAILURE; // Exit with error status
    }

    try {
        // Convert command-line arguments from strings to integers
        std::string serverAddress = argv[1];
        int port = std::stoi(argv[2]);

        // Validate input values to ensure they are reasonable
        if (port <= 0) {
            throw std::invalid_argument("Invalid port number. Port must be a positive integer.");
        }

        // Create a server instance with the given parameters
        Server server(serverAddress, port);
        server.start(); // Start the server
    } catch (const std::exception &e) {
        // Catch and display any errors that occur
        std::cerr << "Error: " << e.what() << std::endl;
        printUsage(argv[0]); // Print usage instructions again
        return EXIT_FAILURE; // Exit with error status
    }

    return EXIT_SUCCESS; // Exit successfully
}
