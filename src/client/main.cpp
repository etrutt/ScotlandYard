#include <iostream>
#include <stdexcept>
#include <memory>

// --- ImGui and SDL2/OpenGL Backend Includes ---
#include "imgui.h"
#include <SDL.h>
#include <SDL_opengl.h>
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"

// Your project headers
#include "client/connection_frame.hpp"
#include "client/lobby_frame.hpp"       // Your lobby UI and state manager
#include "client/client.hpp"            // Your networking class
#include "shared/game_state.hpp"      // GameState structure

// --- INCLUDE THE NEW HPP FILE, NOT THE CPP FILE ---
#include "client/main_game_frame.hpp"

// --- Global Pointers to Manage Application State ---
std::unique_ptr<Client> currentClient = nullptr;
std::unique_ptr<LobbyFrame> lobbyFrame = nullptr;
std::unique_ptr<ConnectionFrame> connectionFrame = nullptr;

// --- Corrected typo (std:: instead of std:) ---
std::unique_ptr<MainFrame> mainFrame = nullptr;

// We use a simple enum to track which UI screen is active
enum class AppState {
    CONNECTING,
    LOBBY,
    GAME
};
AppState currentState = AppState::CONNECTING;

// SDL-related handles
SDL_Window* g_Window = nullptr;
SDL_GLContext g_GLContext = nullptr;

// Forward declaration for setup functions
void setupSdlAndImGui(SDL_Window*& window, SDL_GLContext& gl_context);
void cleanupSdlAndImGui(SDL_Window* window, SDL_GLContext gl_context);

/**
 * @brief Main application entry point.
 */
int main(int, char**) {
    // 1. Initialize the GUI/Rendering Environment
    try {
        setupSdlAndImGui(g_Window, g_GLContext);
    } catch (const std::runtime_error& e) {
        std::cerr << "Initialization failed: " << e.what() << std::endl;
        return 1;
    }

    // 2. Initialization
    // Start by creating the connection frame
    connectionFrame = std::make_unique<ConnectionFrame>();
    std::cout << "Application initialized. Starting in CONNECTING state." << std::endl;


    // 3. Main Render Loop
    bool done = false;
    while (!done) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            // Forward SDL events to ImGui
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT)
                done = true;
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE && event.window.windowID == SDL_GetWindowID(g_Window))
                done = true;
        }

        // Start the ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        // --- Get window dimensions for draw functions ---
        ImGuiIO& io = ImGui::GetIO();
        int w = (int)io.DisplaySize.x;
        int h = (int)io.DisplaySize.y;

        // ImGui::ShowStyleEditor(); // Optional: for debugging styles

        switch (currentState) {
        case AppState::CONNECTING: {
            connectionFrame->Draw();

            if (connectionFrame->shouldAttemptConnect()) {
                connectionFrame->resetConnectFlag(); // Consume the signal

                try {
                    // Attempt network connection
                    std::string addr = connectionFrame->getServerAddress();
                    int port = std::stoi(connectionFrame->getPort());
                    std::string name = connectionFrame->getPlayerName();

                    // 💥 SUCCESS: Transition to LOBBY
                    currentClient = std::make_unique<Client>(addr, port, name);
                    lobbyFrame = std::make_unique<LobbyFrame>(currentClient.get());

                    currentState = AppState::LOBBY;
                    connectionFrame.reset(); // Free memory for connection dialog

                    std::cout << "Connection successful! Entering lobby." << std::endl;

                } catch (const std::exception& e) {
                    ImGui::OpenPopup("Connection Error");
                }
            }

            // Handle the error popup
            if (ImGui::BeginPopupModal("Connection Error", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGui::Text("Failed to connect to server!");
                if (ImGui::Button("OK")) ImGui::CloseCurrentPopup();
                ImGui::EndPopup();
            }
            break;
        }

        case AppState::LOBBY: {
            lobbyFrame->Draw();

            GameState initialGameState;
            if (lobbyFrame->checkGameStart(initialGameState)) {
                // 🎉 GAME START: Transition to GAME state
                currentState = AppState::GAME;
                lobbyFrame.reset(); // Clean up the lobby UI

                std::cout << "Game start confirmed! Transitioning to gameplay UI." << std::endl;

                // --- Create the main game frame HERE, during the transition ---
                mainFrame = std::make_unique<MainFrame>("../assets/switzerland.png");
            }

            break;
        }

        case AppState::GAME: {
            // --- This is where the new class is drawn ---
            if (mainFrame) {
                // Call the draw function, passing in the current window size
                mainFrame->Draw(w, h);
            } else {
                // Fallback in case something went wrong
                ImGui::Begin("Error", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
                ImGui::Text("Error: Game state entered but mainFrame is null.");
                ImGui::End();
            }
            break;
        }
        } // end switch

        // 4. ImGui Rendering and Buffer Swap
        ImGui::Render();

        glViewport(0, 0, w, h); // Use the width and height from above
        glClearColor(0.45f, 0.55f, 0.60f, 1.00f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        SDL_GL_SwapWindow(g_Window);
    }

    // 5. Cleanup
    cleanupSdlAndImGui(g_Window, g_GLContext);
    // All unique_ptrs (currentClient, lobbyFrame, connectionFrame, mainFrame)
    // are automatically cleaned up

    return 0;
}


// --- SDL2/OpenGL Boilerplate (Unchanged) ---

void setupSdlAndImGui(SDL_Window*& window, SDL_GLContext& gl_context) {
    // Setup SDL
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) != 0) {
        throw std::runtime_error("Error: SDL initialization failed: " + std::string(SDL_GetError()));
    }

    // Decide GL+GLSL versions
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);

    // Create window with graphics context
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    SDL_WindowFlags window_flags = (SDL_WindowFlags)(SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    window = SDL_CreateWindow("Race Condition Client",
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              800, 600, window_flags);
    if (!window) {
        throw std::runtime_error("Error: SDL window creation failed: " + std::string(SDL_GetError()));
    }

    gl_context = SDL_GL_CreateContext(window);
    if (!gl_context) {
        throw std::runtime_error("Error: Failed to create GL context: " + std::string(SDL_GetError()));
    }

    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1); // Enable vsync

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls

    // Setup Platform/Renderer backends
    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 150"); // Use GLSL 150 for Core Profile
}

void cleanupSdlAndImGui(SDL_Window* window, SDL_GLContext gl_context) {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();
}







// #include <iostream>
// #include <stdexcept>
// #include <memory>

// // --- ImGui and SDL2/OpenGL Backend Includes ---
// #include "imgui.h"
// #include <SDL.h>
// #include <SDL_opengl.h>
// #include "backends/imgui_impl_sdl2.h"
// #include "backends/imgui_impl_opengl3.h"

// // Your project headers
// #include "client/connection_frame.hpp" // <-- ADDED
// #include "client/lobby_frame.hpp"     // Your lobby UI and state manager
// #include "client/client.hpp"          // Your networking class
// #include "client/main_game_frame.cpp"
// #include "shared/game_state.hpp" // GameState structure

// // --- Global Pointers to Manage Application State ---
// std::unique_ptr<Client> currentClient = nullptr;
// std::unique_ptr<LobbyFrame> lobbyFrame = nullptr;
// std::unique_ptr<ConnectionFrame> connectionFrame = nullptr; // <-- ADDED
// std:unique_ptr<MainFrame> mainFrame = nullptr;

// // We use a simple enum to track which UI screen is active
// enum class AppState {
//     CONNECTING, // <-- ADDED
//     LOBBY,
//     GAME
// };
// AppState currentState = AppState::CONNECTING; // <-- CHANGED

// // SDL-related handles
// SDL_Window* g_Window = nullptr;
// SDL_GLContext g_GLContext = nullptr;

// // Forward declaration for setup functions
// void setupSdlAndImGui(SDL_Window*& window, SDL_GLContext& gl_context);
// void cleanupSdlAndImGui(SDL_Window* window, SDL_GLContext gl_context);

// /**
//  * @brief Main application entry point.
//  */
// int main(int, char**) {
//     // 1. Initialize the GUI/Rendering Environment
//     try {
//         setupSdlAndImGui(g_Window, g_GLContext);
//     } catch (const std::runtime_error& e) {
//         std::cerr << "Initialization failed: " << e.what() << std::endl;
//         return 1;
//     }

//     // 2. Initialization
//     // Start by creating the connection frame
//     connectionFrame = std::make_unique<ConnectionFrame>();
//     std::cout << "Application initialized. Starting in CONNECTING state." << std::endl;


//     // 3. Main Render Loop
//     bool done = false;
//     while (!done) {
//         SDL_Event event;
//         while (SDL_PollEvent(&event)) {
//             // Forward SDL events to ImGui
//             ImGui_ImplSDL2_ProcessEvent(&event);
//             if (event.type == SDL_QUIT)
//                 done = true;
//             if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE && event.window.windowID == SDL_GetWindowID(g_Window))
//                 done = true;
//         }

//         // Start the ImGui frame
//         ImGui_ImplOpenGL3_NewFrame();
//         ImGui_ImplSDL2_NewFrame();
//         ImGui::NewFrame();


//         ImGui::ShowStyleEditor();

//         switch (currentState) {
//         case AppState::CONNECTING: {
//             connectionFrame->Draw();

//             if (connectionFrame->shouldAttemptConnect()) {
//                 connectionFrame->resetConnectFlag(); // Consume the signal

//                 try {
//                     // Attempt network connection
//                     std::string addr = connectionFrame->getServerAddress();
//                     int port = std::stoi(connectionFrame->getPort());
//                     std::string name = connectionFrame->getPlayerName();

//                     // 💥 SUCCESS: Transition to LOBBY
//                     currentClient = std::make_unique<Client>(addr, port, name);
//                     lobbyFrame = std::make_unique<LobbyFrame>(currentClient.get());

//                     currentState = AppState::LOBBY;
//                     connectionFrame.reset(); // Free memory for connection dialog

//                     std::cout << "Connection successful! Entering lobby." << std::endl;

//                 } catch (const std::exception& e) {
//                     ImGui::OpenPopup("Connection Error");
//                 }
//             }

//             // Handle the error popup
//             if (ImGui::BeginPopupModal("Connection Error", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
//                 ImGui::Text("Failed to connect to server!");
//                 if (ImGui::Button("OK")) ImGui::CloseCurrentPopup();
//                 ImGui::EndPopup();
//             }
//             break;
//         }

//         case AppState::LOBBY: {
//             lobbyFrame->Draw();

//             GameState initialGameState;
//             if (lobbyFrame->checkGameStart(initialGameState)) {
//                 // 🎉 GAME START: Transition to GAME state
//                 currentState = AppState::GAME;
//                 lobbyFrame.reset(); // Clean up the lobby UI
//                 std::cout << "Game start confirmed! Transitioning to gameplay UI." << std::endl;
//                 // You would now create your main game UI object here
//             }
//             //mainFrame = std::make_unique<MainFrame>("switzerland.png");

//             break;
//         }

//         case AppState::GAME: {
//             // Placeholder for the main game screen
//             ImGui::Begin("Game In Progress", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
//             ImGui::Text("The game has started!");
//             // You would pass initialGameState to your game logic/renderer here
//             ImGui::End();
//             break;
//         }
//         }



//         // 4. ImGui Rendering and Buffer Swap
//         ImGui::Render();

//         ImGuiIO& io = ImGui::GetIO();
//         glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
//         glClearColor(0.45f, 0.55f, 0.60f, 1.00f);
//         glClear(GL_COLOR_BUFFER_BIT);

//         ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

//         SDL_GL_SwapWindow(g_Window);
//     }

//     // 5. Cleanup
//     cleanupSdlAndImGui(g_Window, g_GLContext);
//     // All unique_ptrs (currentClient, lobbyFrame, connectionFrame) are automatically cleaned up

// return 0;
// }


// // --- SDL2/OpenGL Boilerplate (Unchanged) ---

// void setupSdlAndImGui(SDL_Window*& window, SDL_GLContext& gl_context) {
//     // Setup SDL
//     if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) != 0) {
//         throw std::runtime_error("Error: SDL initialization failed: " + std::string(SDL_GetError()));
//     }

//     // Decide GL+GLSL versions
//     SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
//     SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
//     SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
//     SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);

//     // Create window with graphics context
//     SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
//     SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
//     SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

//     SDL_WindowFlags window_flags = (SDL_WindowFlags)(SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
//     window = SDL_CreateWindow("Race Condition Client",
//                               SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
//                               800, 600, window_flags);
//     if (!window) {
//         throw std::runtime_error("Error: SDL window creation failed: " + std::string(SDL_GetError()));
//     }

//     gl_context = SDL_GL_CreateContext(window);
//     if (!gl_context) {
//         throw std::runtime_error("Error: Failed to create GL context: " + std::string(SDL_GetError()));
//     }

//     SDL_GL_MakeCurrent(window, gl_context);
//     SDL_GL_SetSwapInterval(1); // Enable vsync

//     // Setup Dear ImGui context
//     IMGUI_CHECKVERSION();
//     ImGui::CreateContext();
//     ImGui::StyleColorsDark();
//     ImGuiIO& io = ImGui::GetIO(); (void)io;
//     io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls

//     // Setup Platform/Renderer backends
//     ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
//     ImGui_ImplOpenGL3_Init("#version 150"); // Use GLSL 150 for Core Profile
// }

// void cleanupSdlAndImGui(SDL_Window* window, SDL_GLContext gl_context) {
//     ImGui_ImplOpenGL3_Shutdown();
//     ImGui_ImplSDL2_Shutdown();
//     ImGui::DestroyContext();

//     SDL_GL_DeleteContext(gl_context);
//     SDL_DestroyWindow(window);
//     SDL_Quit();
// }
