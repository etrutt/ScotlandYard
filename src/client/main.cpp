#include <SDL.h>
#include <SDL_opengl.h>
#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"

#include "client/connection_frame.hpp"
#include "client/lobby_frame.hpp"

enum class AppState { Connection, Lobby };

int main() {
    // --- Init SDL + ImGui ---
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER);
    SDL_Window* window = SDL_CreateWindow("RaceCondition Client",
                                          SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_SetSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 130");

    bool done = false;
    SDL_Event event;
    AppState state = AppState::Connection;
    ConnectionFrame connectionFrame;
    LobbyFrame* lobbyFrame = nullptr;
    Client* client = nullptr;

    while (!done) {
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT) {
                done = true;  // Clicked window close button
            }
            if (event.type == SDL_WINDOWEVENT &&
                event.window.event == SDL_WINDOWEVENT_CLOSE &&
                event.window.windowID == SDL_GetWindowID(window)) {
                done = true;  // Handles OS window close specifically
            }
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
                done = true;  // ESC closes the app
            }
        }

        if (done)
            break; // exit render loop before drawing ImGui again

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        if (state == AppState::Connection) {
            bool switchToLobby = false;
            client = connectionFrame.render(switchToLobby);
            if (switchToLobby && client) {
                // Hardcoding "Player" as name for now, you can change this
                lobbyFrame = new LobbyFrame(client, "Player");
                state = AppState::Lobby;
            }
        } else if (state == AppState::Lobby) {
            // We no longer check for "backToConnection"
            // Just render the lobby.
            // The only way to exit this state is to set 'done = true' by closing the window.
            bool unused = false;
            lobbyFrame->render(unused);
        }

        ImGui::Render();
        glViewport(0, 0, 1280, 720);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }

    // --- Cleanup ---
    // This will now be called when the loop exits,
    // triggering the destructors in the correct order.
    delete lobbyFrame;
    delete client;

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();
}




// #include <SDL.h>
// #include <SDL_opengl.h>
// #include "imgui.h"
// #include "backends/imgui_impl_sdl2.h"
// #include "backends/imgui_impl_opengl3.h"

// #include "client/connection_frame.hpp"
// #include "client/lobby_frame.hpp"

// enum class AppState { Connection, Lobby , Game};

// int main() {
//     // --- Init SDL + ImGui ---
//     SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER);
//     SDL_Window* window = SDL_CreateWindow("RaceCondition Client",
//                                           SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
//                                           1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
//     SDL_GLContext gl_context = SDL_GL_CreateContext(window);
//     SDL_GL_SetSwapInterval(1);

//     IMGUI_CHECKVERSION();
//     ImGui::CreateContext();
//     ImGui::StyleColorsDark();
//     ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
//     ImGui_ImplOpenGL3_Init("#version 130");

//     bool done = false;
//     SDL_Event event;
//     AppState state = AppState::Connection;
//     ConnectionFrame connectionFrame;
//     LobbyFrame* lobbyFrame = nullptr;
//     Client* client = nullptr;

//     while (!done) {
//         while (SDL_PollEvent(&event)) {
//             ImGui_ImplSDL2_ProcessEvent(&event);
//             if (event.type == SDL_QUIT) {
//                 done = true; // Clicked window close button
//             }
//             if (event.type == SDL_WINDOWEVENT &&
//                 event.window.event == SDL_WINDOWEVENT_CLOSE &&
//                 event.window.windowID == SDL_GetWindowID(window)) {
//                 done = true;  // Handles OS window close specifically
//             }
//             if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
//                 done = true;  // ESC closes the app
//             }
//         }

//         if (done)
//             break; // exit render loop before drawing ImGui again

//         ImGui_ImplOpenGL3_NewFrame();
//         ImGui_ImplSDL2_NewFrame();
//         ImGui::NewFrame();

//         if (state == AppState::Connection) {
//             bool switchToLobby = false;
//             client = connectionFrame.render(switchToLobby);
//             if (switchToLobby && client) {
//                 lobbyFrame = new LobbyFrame(client, "Player");
//                 state = AppState::Lobby;
//             }
//         } else if (state == AppState::Lobby) {
//             bool backToConnection = false;
//             if (!lobbyFrame->render(backToConnection) || backToConnection) {
//                 delete lobbyFrame;
//                 lobbyFrame = nullptr;

//                 //delete client;
//                 client = nullptr;
//                 state = AppState::Connection;
//             }
//         }

//         ImGui::Render();
//         glViewport(0, 0, 1280, 720);
//         glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
//         glClear(GL_COLOR_BUFFER_BIT);
//         ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
//         SDL_GL_SwapWindow(window);
//     }


//     delete lobbyFrame;
//     delete client;

//     ImGui_ImplOpenGL3_Shutdown();
//     ImGui_ImplSDL2_Shutdown();
//     ImGui::DestroyContext();
//     SDL_GL_DeleteContext(gl_context);
//     SDL_DestroyWindow(window);
//     SDL_Quit();
// }
