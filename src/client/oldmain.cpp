#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>

// --- ImGui and SDL2/OpenGL Backend Includes ---
#include <SDL.h>
#include <SDL_opengl.h>
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl2.h"
#include "imgui.h"

// Your project headers
#include "client/client.hpp" // Your networking class
#include "client/connection_frame.hpp"
#include "client/lobby_frame.hpp" // Your lobby UI and state manager
#include "shared/game_state.hpp" // GameState structure

// --- INCLUDE THE NEW HPP FILE, NOT THE CPP FILE ---
#include "client/main_game_frame.hpp"
#include "client/style.hpp"

// --- Global Pointers to Manage Application State ---
std::unique_ptr<Client> currentClient = nullptr;
std::unique_ptr<LobbyFrame> lobbyFrame = nullptr;
std::unique_ptr<ConnectionFrame> connectionFrame = nullptr;

std::unique_ptr<MainFrame> mainFrame = nullptr;

std::mutex g_stateMutex; // The lock
std::optional<GameState> g_pendingState; // The mailbox

// We use a simple enum to track which UI screen is active
enum class AppState { DEFAULT, CONNECTING, LOBBY, GAME, END };
AppState currentState = AppState::CONNECTING;

// SDL-related handles
SDL_Window *g_Window = nullptr;
SDL_GLContext g_GLContext = nullptr;


// -------
ImFont* regularfont = nullptr;
ImFont* numberfont = nullptr;


// Forward declaration for setup functions
void setupSdlAndImGui(SDL_Window *&window, SDL_GLContext &gl_context);
void cleanupSdlAndImGui(SDL_Window *window, SDL_GLContext gl_context);
// void setModernImGuiStyle();


/**
 * @brief Main application entry point.
 */
int main(int, char **) {
    // 1. Initialize the GUI/Rendering Environment
    try {
        setupSdlAndImGui(g_Window, g_GLContext);
    } catch (const std::runtime_error &e) {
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
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE &&
                event.window.windowID == SDL_GetWindowID(g_Window))
                done = true;
        }

        // Start the ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        // --- Get window dimensions for draw functions ---
        ImGuiIO &io = ImGui::GetIO();
        int w = (int) io.DisplaySize.x;
        int h = (int) io.DisplaySize.y;

        // ImGui::ShowStyleEditor(); // Optional: for debugging styles ---------------------------------------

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

                    } catch (const std::exception &e) {
                        ImGui::OpenPopup("Connection Error");
                    }
                }

                // Handle the error popup
                if (ImGui::BeginPopupModal("Connection Error", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                    ImGui::Text("Failed to connect to server!");
                    if (ImGui::Button("OK"))
                        ImGui::CloseCurrentPopup();
                    ImGui::EndPopup();
                }
                break;
            }

            case AppState::LOBBY: {

                if (lobbyFrame) {
                    // 1. Draw Lobby (This processes network messages internally)
                    lobbyFrame->Draw();

                    // 2. Check if Lobby received the "start_game" signal
                    GameState initialState;
                    if (lobbyFrame->checkGameStart(initialState)) {

                        // --- THE HANDOVER ---

                        // A. Transition the generic App State
                        currentState = AppState::GAME;

                        // B. Create the Main Game UI
                        // (Ensure path matches your assets)
                        mainFrame = std::make_unique<MainFrame>("../assets/switzerland.png");

                        // C. INJECT THE INITIAL DATA
                        // We take the data LobbyFrame captured and give it to MainFrame immediately.
                        mainFrame->updateGameState(initialState);

                        if (currentClient) {
                            mainFrame->setLocalPlayerId(currentClient->getPlayerId());
                        }

                        // D. OVERWRITE THE CALLBACK
                        // Now we install the "Mailbox" callback for the rest of the game.
                        currentClient->setUpdateCallback([&](const std::string &msgPayload) {
                            try {
                                nlohmann::json jsonMsg = nlohmann::json::parse(msgPayload);

                                // We only care about updates now, because start_game is already done.
                                if (jsonMsg.contains("type") && jsonMsg["type"] == "update_game_state") {
                                    if (jsonMsg.contains("gameState")) {
                                        GameState newState;
                                        from_json(jsonMsg["gameState"], newState);

                                        // Thread-Safe Mailbox delivery
                                        std::lock_guard<std::mutex> lock(g_stateMutex);
                                        g_pendingState = newState;
                                    }
                                }
                            } catch (...) { /* Handle errors */
                            }
                        });

                        // E. Cleanup Lobby (Optional, saves memory)
                        lobbyFrame.reset();
                    }
                }
                break;
            }

            case AppState::GAME: {
                // --- This is where the new class is drawn ---
                if (mainFrame) {
                    // 1. Open the mailbox
                    {
                        std::lock_guard<std::mutex> lock(g_stateMutex);
                        if (g_pendingState.has_value()) {
                            // 2. Update the UI with the new data
                            mainFrame->updateGameState(g_pendingState.value());

                            // 3. Clear the mailbox
                            g_pendingState.reset();
                        }
                    }

                    // 4. Draw the frame
                    int w, h;
                    SDL_GetWindowSize(g_Window, &w, &h);
                    mainFrame->Draw(w, h);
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

void setupSdlAndImGui(SDL_Window *&window, SDL_GLContext &gl_context) {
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

    SDL_WindowFlags window_flags =
            (SDL_WindowFlags) (SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    window = SDL_CreateWindow("Race Condition Client", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600,
                              window_flags);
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
    setModernImGuiStyle();
    // ImGui::StyleColorsDark();
    ImGuiIO &io = ImGui::GetIO();
    (void) io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls

    // Setup Platform/Renderer backends
    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 150"); // Use GLSL 150 for Core Profile
}

void cleanupSdlAndImGui(SDL_Window *window, SDL_GLContext gl_context) {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
