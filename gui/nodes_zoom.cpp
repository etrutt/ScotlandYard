#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <vector>
#include <cmath>
#include <SDL2/SDL_image.h>


// Simple node structure
struct Node {
    ImVec2 pos;
    bool marked = false;
};

// Distance check helper
bool IsPointInsideCircle(const ImVec2& point, const ImVec2& center, float radius) {
    float dx = point.x - center.x;
    float dy = point.y - center.y;
    return (dx * dx + dy * dy) <= radius * radius;
}

int main(int, char**) {

    // --- SDL and OpenGL initialization ---
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("Zoomable Clickable Nodes",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1);

    // --- ImGui setup ---
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 130");


    int surface_width = 0;
    int surface_height = 0;

    SDL_Surface* surface = IMG_Load("switzerland.png");
    GLuint tex = 0;
    if (!surface) {
        SDL_Log("Failed to load image: %s", IMG_GetError());
    } else {
        surface_width = surface->w;
        surface_height = surface->h;

        GLenum format = (surface->format->BytesPerPixel == 4) ? GL_RGBA : GL_RGB;

        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                     surface->w, surface->h, 0,
                     format, GL_UNSIGNED_BYTE, surface->pixels);
        glBindTexture(GL_TEXTURE_2D, 0);
        SDL_FreeSurface(surface);
    }


    // --- Example nodes ---
    std::vector<Node> nodes = {
        {{150, 150}, false},
        {{300, 250}, false},
        {{500, 200}, false},
        {{400, 400}, false},
    };
    const float base_node_radius = 10.0f;

    // --- Zoom / Pan state ---
    float zoom = 1.0f;            // Current zoom factor
    const float zoom_speed = 0.1f;
    ImVec2 origin(0,0);           // Top-left of the "map"

    // --- Panning state ---
    bool is_panning = false;
    ImVec2 pan_start_mouse;
    ImVec2 pan_start_origin;

    // --- Main loop ---
    bool done = false;
    SDL_Event event;
    while (!done) {
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT)
                done = true;

            // Handle mouse wheel for zoom (mouse-centered)
            if (event.type == SDL_MOUSEWHEEL) {
                ImVec2 mouse_pos = ImGui::GetIO().MousePos;

                // Convert mouse screen position to map coordinates
                ImVec2 map_before = ImVec2(
                    (mouse_pos.x - origin.x) / zoom,
                    (mouse_pos.y - origin.y) / zoom
                );

                // Update zoom
                if (event.wheel.y > 0) zoom += zoom_speed;
                if (event.wheel.y < 0) zoom -= zoom_speed;
                if (zoom < 0.1f) zoom = 0.1f;
                if (zoom > 10.0f) zoom = 10.0f;

                // Adjust origin so the mouse stays at the same map location
                origin.x = mouse_pos.x - map_before.x * zoom;
                origin.y = mouse_pos.y - map_before.y * zoom;
            }
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();
        // --- Map window ---
        // // Fix window to top-left corner of the OS/SDL window
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2(800, 600)); // Optional: match SDL window size

        ImGui::Begin("Scotland Yard Map", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);

        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        ImVec2 win_pos = ImGui::GetWindowPos();
        ImVec2 win_size = ImGui::GetWindowSize();



        //ImDrawList* draw_list = ImGui::GetWindowDrawList();
        ImVec2 mouse_pos = ImGui::GetIO().MousePos;

        if (ImGui::IsWindowHovered()) {
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
                // Start panning
                is_panning = true;
                pan_start_mouse = mouse_pos;
                pan_start_origin = origin;
            }

            if (ImGui::IsMouseReleased(ImGuiMouseButton_Right)) {
                // Stop panning
                is_panning = false;
            }

            if (is_panning && ImGui::IsMouseDragging(ImGuiMouseButton_Right)) {
                // Move origin based on mouse delta
                ImVec2 delta = ImVec2(mouse_pos.x - pan_start_mouse.x,
                                      mouse_pos.y - pan_start_mouse.y);
                origin.x = pan_start_origin.x + delta.x;
                origin.y = pan_start_origin.y + delta.y;
            }
        }

        // Handle clicks
        if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            for (auto& node : nodes) {
                ImVec2 node_screen_pos = ImVec2(origin.x + node.pos.x * zoom,
                                                origin.y + node.pos.y * zoom);
                float node_radius = base_node_radius * zoom;
                if (IsPointInsideCircle(mouse_pos, node_screen_pos, node_radius)) {
                    node.marked = !node.marked;
                }
            }
        }


        // Draw the texture as a background
        if (tex) {
            // Image top-left corner = origin (applies pan)
            ImVec2 image_tl = ImVec2(origin.x, origin.y);

            // Image size affected by zoom
            float image_w = surface_width * zoom;
            float image_h = surface_height * zoom;

            ImVec2 image_br = ImVec2(origin.x + image_w, origin.y + image_h);

            // Draw the zoomed + panned image
            draw_list->AddImage(
                                (void*)(intptr_t)tex,
                                image_tl,
                                image_br
                                );
        }



        // Draw nodes
        for (auto& node : nodes) {
            ImVec2 node_screen_pos = ImVec2(origin.x + node.pos.x * zoom,
                                            origin.y + node.pos.y * zoom);
            float node_radius = base_node_radius * zoom;
            ImU32 color = node.marked ? IM_COL32(100, 255, 100, 255) : IM_COL32(50, 50, 50, 255);
            draw_list->AddCircleFilled(node_screen_pos, node_radius, color);
        }

        ImGui::Dummy(ImVec2(800, 600));
        ImGui::End();

        // --- Render ---
        ImGui::Render();
        int w, h;
        SDL_GetWindowSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }

    // --- Cleanup ---
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    IMG_Quit();
    SDL_Quit();


    return 0;
}


/* komisch ----------------------
#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <vector>
#include <cmath>

// Simple node structure
struct Node {
    ImVec2 pos;
    bool marked = false;
};

// Distance check helper
bool IsPointInsideCircle(const ImVec2& point, const ImVec2& center, float radius) {
    float dx = point.x - center.x;
    float dy = point.y - center.y;
    return (dx * dx + dy * dy) <= radius * radius;
}

int main(int, char**) {
    // --- SDL and OpenGL initialization ---
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("Zoomable Clickable Nodes",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1);

    // --- ImGui setup ---
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 130");

    // --- Example nodes ---
    std::vector<Node> nodes = {
        {{150, 150}, false},
        {{300, 250}, false},
        {{500, 200}, false},
        {{400, 400}, false},
    };
    const float base_node_radius = 20.0f;

    // --- Zoom / Pan state ---
    float zoom = 1.0f;            // Current zoom factor
    const float zoom_speed = 0.1f;
    ImVec2 origin(0,0);           // Top-left of the "map"

    // --- Main loop ---
    bool done = false;
    SDL_Event event;

    // Global or local
    //float zoom = 1.0f;
    float zoom_delta = 0.0f;

    while (!done) {
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT) done = true;

            if (event.type == SDL_MOUSEWHEEL) {
                zoom_delta += (event.wheel.y > 0 ? zoom_speed : -zoom_speed);
            }
        }



        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();


        ImGui::Begin("Scotland Yard Map");

        // Compute origin inside the window, not absolute cursor
        ImVec2 window_pos = ImGui::GetWindowPos();
        ImVec2 content_min = ImGui::GetWindowContentRegionMin();
        ImVec2 base_origin = ImVec2(window_pos.x + content_min.x, window_pos.y + content_min.y);
        ImVec2 draw_origin = ImVec2(origin.x + base_origin.x, origin.y + base_origin.y);

        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        ImVec2 mouse_pos = ImGui::GetIO().MousePos;

        // Mouse relative to the map
        ImVec2 mouse_rel = ImVec2(mouse_pos.x - origin.x, mouse_pos.y - origin.y);

        // Apply zoom if there was a wheel event
        if (zoom_delta != 0.0f) {
            ImVec2 map_before = ImVec2(mouse_rel.x / zoom, mouse_rel.y / zoom);

            zoom += zoom_delta;
            if (zoom < 0.1f) zoom = 0.1f;
            if (zoom > 10.0f) zoom = 10.0f;

            // Adjust origin so mouse stays at the same map position
            origin.x = mouse_pos.x - map_before.x * zoom - base_origin.x;
            origin.y = mouse_pos.y - map_before.y * zoom - base_origin.y;

            zoom_delta = 0.0f;
        }


        // Handle clicks
        if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            for (auto& node : nodes) {
                ImVec2 node_screen_pos = ImVec2(draw_origin.x + node.pos.x * zoom,
                                                draw_origin.y + node.pos.y * zoom);
                float node_radius = base_node_radius * zoom;
                if (IsPointInsideCircle(mouse_pos, node_screen_pos, node_radius)) {
                    node.marked = !node.marked;
                }
            }
        }

        // Draw nodes
        for (auto& node : nodes) {
            ImVec2 node_screen_pos = ImVec2(origin.x + node.pos.x * zoom,
                                            origin.y + node.pos.y * zoom);
            float node_radius = base_node_radius * zoom;
            ImU32 color = node.marked ? IM_COL32(255, 100, 100, 255) : IM_COL32(200, 200, 200, 255);
            draw_list->AddCircleFilled(node_screen_pos, node_radius, color);
        }

        ImGui::Dummy(ImVec2(800, 600));
        ImGui::End();

        // --- Render ---
        ImGui::Render();
        int w, h;
        SDL_GetWindowSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }

    // --- Cleanup ---
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
*/
