#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>

// --- ImGui and SDL2/OpenGL Backend Includes ---
#include <SDL.h>
#include <SDL_opengl.h>
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl2.h"
#include "imgui.h"

// Project headers
#include "client/client.hpp"
#include "client/connection_frame.hpp"
#include "client/lobby_frame.hpp"

#include "shared/chat_entry.hpp"
#include "shared/game_state.hpp" // GameState structure

#include "client/game_end_frame.hpp"
#include "client/main_game_frame.hpp"
#include "client/style.hpp"
#include "shared/game_state.hpp"

// --- Global State ---
std::unique_ptr<Client> currentClient = nullptr;
std::mutex g_stateMutex;
std::optional<GameState> g_pendingState;
std::optional<ChatEntry> g_pendingMessage;
std::optional<GameEndMessage> g_pendingEnd;
GameState g_lastStateSnapshot;
bool g_hasStateSnapshot = false;

// Fonts defined in style.hpp (extern)
ImFont *regularfont = nullptr;
ImFont *numberfont = nullptr;


bool GuiTesting = false;


// --- Draw Helpers (The Fix) ---
// These overloads allow the template to call Draw() uniformly,
// regardless of whether the specific frame needs arguments or not.

inline void RenderFrameWrapper(ConnectionFrame *f, int, int) { f->Draw(); }

inline void RenderFrameWrapper(LobbyFrame *f, int, int) { f->Draw(); }

inline void RenderFrameWrapper(MainFrame *f, int width, int height) { f->Draw(width, height); }

inline void RenderFrameWrapper(GameEndFrame *f, int width, int height) { f->Draw(width, height); }

// --- Window Management Helpers ---

void CleanupCurrentWindow(SDL_Window *window, SDL_GLContext gl_context) {
    if (ImGui::GetCurrentContext()) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
    }
    if (gl_context)
        SDL_GL_DeleteContext(gl_context);
    if (window)
        SDL_DestroyWindow(window);
}

bool SetupNewWindow(const char *title, int width, int height, SDL_Window *&window, SDL_GLContext &gl_context) {
    // Setup SDL attributes
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    SDL_WindowFlags window_flags =
            (SDL_WindowFlags) (SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, window_flags);

    // use a maximized window
    if (!strcmp(title, "Race Condition Game") or !strcmp(title, "Game Over"))
        SDL_MaximizeWindow(window);

    if (!window)
        return false;

    gl_context = SDL_GL_CreateContext(window);
    if (!gl_context)
        return false;

    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1); // Enable vsync

    // Setup Dear ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Setup Platform/Renderer backends
    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 150");

    // Re-apply style (defined in style.hpp)
    setModernImGuiStyle();

    return true;
}

// Generic Render Loop
template<typename FrameType>
bool RunPhaseLoop(SDL_Window *window, FrameType *frameObj, std::function<bool()> phaseExitCondition) {
    ImGuiIO &io = ImGui::GetIO();
    bool done = false;
    bool proceedToNext = false;

    while (!done) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT) {
                done = true;
                proceedToNext = false;
            }
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE &&
                event.window.windowID == SDL_GetWindowID(window)) {
                done = true;
                proceedToNext = false;
            }
        }

        if (phaseExitCondition()) {
            done = true;
            proceedToNext = true;
            continue;
        }

        // Start Frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        // Set full window size for ImGui windows
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

        // For colorselection over additional window
        // ImGui::ShowStyleEditor();

        // FIXED: Use the wrapper wrapper instead of calling Draw directly
        RenderFrameWrapper(frameObj, (int) io.DisplaySize.x, (int) io.DisplaySize.y);

        ImGui::PopStyleVar();

        // Rendering
        ImGui::Render();
        glViewport(0, 0, (int) io.DisplaySize.x, (int) io.DisplaySize.y);
        glClearColor(0.12f, 0.12f, 0.12f, 1.00f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }
    return proceedToNext;
}

int main(int argc, char *argv[]) {
    // GuiTesting flag
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--gui-testing") {
            GuiTesting = true;
        }
    }


    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) != 0) {
        return -1;
    }

    SDL_Window *window = nullptr;
    SDL_GLContext gl_context = nullptr;


    // ==========================================
    // PHASE 1: CONNECTION
    // ==========================================

    if (!SetupNewWindow("Connection", 300, 350, window, gl_context))
        return -1;

    auto connectionFrame = std::make_unique<ConnectionFrame>();
    bool connected = RunPhaseLoop<ConnectionFrame>(window, connectionFrame.get(), [&]() -> bool {
        if (connectionFrame->shouldAttemptConnect()) {
            try {
                currentClient = std::make_unique<Client>(connectionFrame->getServerAddress(),
                                                         std::stoi(connectionFrame->getPort()),
                                                         connectionFrame->getPlayerName());
                connectionFrame->resetConnectFlag();
                return true;
            } catch (const std::exception &e) {
                std::cerr << "Connection failed: " << e.what() << std::endl;
                connectionFrame->resetConnectFlag();
            }
        }
        return false;
    });

    CleanupCurrentWindow(window, gl_context);
    if (!connected) {
        SDL_Quit();
        return 0;
    }


    // Repeat lobby -> game -> recap until the user closes during lobby/game.
    while (true) {
        // ==========================================
        // PHASE 2: LOBBY
        // ==========================================
        if (!SetupNewWindow("Lobby", 500, 500, window, gl_context))
            return -1;

        GameState initialGameState;
        auto lobbyFrame = std::make_unique<LobbyFrame>(currentClient.get());

        bool gameStarted = RunPhaseLoop<LobbyFrame>(
                window, lobbyFrame.get(), [&]() -> bool { return lobbyFrame->checkGameStart(initialGameState); });

        // Stop delivering lobby updates before destroying the frame to avoid callbacks into freed memory.
        currentClient->setUpdateCallback(nullptr);


        CleanupCurrentWindow(window, gl_context);
        lobbyFrame.reset();
        if (!gameStarted) {
            break; // user closed the lobby window
        }

        // ==========================================
        // PHASE 3: MAIN GAME
        // ==========================================
        if (!SetupNewWindow("Race Condition Game", 1024, 768, window, gl_context))
            return -1;


        GameEdition finalEdition = currentClient->getTempEdition();
        std::string path;
        if (finalEdition == GameEdition::SWISS) {
            path = "../assets/map_export.png";
        } else {
            path = "../assets/map_large.png";
        }
        auto mainFrame = std::make_unique<MainFrame>(path, currentClient.get(), finalEdition);

        mainFrame->setLocalPlayerId(currentClient->getPlayerId());
        mainFrame->updateGameState(initialGameState);

        g_pendingState.reset();
        g_pendingMessage.reset();
        g_pendingEnd.reset();
        g_hasStateSnapshot = true;
        g_lastStateSnapshot = initialGameState;

        // Hook up network updates

        currentClient->setUpdateCallback([&](const std::string &msgPayload) {
            try {
                nlohmann::json jsonMsg = nlohmann::json::parse(msgPayload);
                if (jsonMsg.contains("action") && jsonMsg["action"] == "update_game_state") {
                    if (jsonMsg.contains("gameState")) {
                        GameState newState;
                        from_json(jsonMsg["gameState"], newState);

                        // Thread-Safe Mailbox delivery
                        std::lock_guard<std::mutex> lock(g_stateMutex);
                        g_pendingState = newState;
                        g_lastStateSnapshot = newState;
                        g_hasStateSnapshot = true;
                    }
                }

                if (jsonMsg.contains("action") && jsonMsg["action"] == "receive_chat") {

                    if (jsonMsg.contains("entry")) {
                        ChatEntry newEntry;
                        from_json(jsonMsg["entry"], newEntry);


                        std::lock_guard<std::mutex> lock(g_stateMutex);
                        g_pendingMessage = newEntry;
                    }
                }

                if (jsonMsg.contains("action") && jsonMsg["action"] == "error") {
                    if (jsonMsg.contains("message")) {
                        ChatEntry errorEntry;
                        std::string errorText;
                        from_json(jsonMsg["message"], errorText);

                        errorEntry.text = errorText;
                        errorEntry.senderName = "[System]";
                        std::lock_guard<std::mutex> lock(g_stateMutex);
                        g_pendingMessage = errorEntry;
                    }
                }

                if (jsonMsg.contains("action") && jsonMsg["action"] == "help") {
                    if (jsonMsg.contains("message")) {
                        ChatEntry helpEntry;
                        std::string helpText;
                        from_json(jsonMsg["message"], helpText);

                        helpEntry.senderId = -2;
                        helpEntry.text = helpText;
                        helpEntry.senderName = "[System]";
                        if (helpText == "Mr. X used a double Move, it is now twice his turn.") {
                            helpEntry.senderId = -3;
                        }
                        std::lock_guard<std::mutex> lock(g_stateMutex);
                        g_pendingMessage = helpEntry;
                    }
                }

                if (jsonMsg.contains("action") && jsonMsg["action"] == "game_end") {
                    GameEndMessage endMessage;
                    from_json(jsonMsg, endMessage);
                    std::lock_guard<std::mutex> lock(g_stateMutex);
                    g_pendingEnd = endMessage;
                }
            } catch (...) {
            }
        });

        std::optional<GameEndMessage> receivedEndMessage;

        RunPhaseLoop<MainFrame>(window, mainFrame.get(), [&]() -> bool {
            std::lock_guard<std::mutex> lock(g_stateMutex);
            if (g_pendingState.has_value()) {
                mainFrame->updateGameState(g_pendingState.value());
                g_pendingState.reset();
            }
            if (g_pendingMessage.has_value()) {
                mainFrame->updateMessages(g_pendingMessage.value());
                g_pendingMessage.reset();
            }
            if (g_pendingEnd.has_value()) {
                receivedEndMessage = g_pendingEnd;
                g_pendingEnd.reset();
                return true;
            }
            return false; // Game loop runs until window close
        });

        mainFrame.reset();
        CleanupCurrentWindow(window, gl_context);

        if (!receivedEndMessage.has_value()) {
            break; // user closed the game window before receiving end message
        }

        // ==========================================
        // PHASE 4: GAME END RECAP
        // ==========================================
        if (!SetupNewWindow("Game Over", 1000, 750, window, gl_context))
            return -1;

        GameState recapState = g_hasStateSnapshot ? g_lastStateSnapshot : initialGameState;

        auto endFrame = std::make_unique<GameEndFrame>(receivedEndMessage.value(), recapState, path, finalEdition,
                                                       currentClient.get());

        RunPhaseLoop<GameEndFrame>(window, endFrame.get(), [&]() -> bool { return endFrame->shouldClose(); });

        endFrame.reset();
        CleanupCurrentWindow(window, gl_context);
        // loop back to lobby
    }


    SDL_Quit();

    return 0;
}
