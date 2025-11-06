#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <SDL2/SDL_image.h>
#include <vector>
#include <cmath>

// ==========================
// Node structure
// ==========================
struct Node {
    ImVec2 pos;
    bool marked = false;
    ImU32 colorA = IM_COL32(0, 200, 255, 255); // Left half
    ImU32 colorB = IM_COL32(255, 50, 50, 255); // Right half
};

// ==========================
// Helper functions
// ==========================
bool IsPointInsideCircle(const ImVec2& point, const ImVec2& center, float radius) {
    float dx = point.x - center.x;
    float dy = point.y - center.y;
    return (dx * dx + dy * dy) <= radius * radius;
}

// ==========================
// Main
// ==========================
int main(int, char**) {
    SDL_Init(SDL_INIT_VIDEO);
    IMG_Init(IMG_INIT_PNG);

    SDL_Window* window = SDL_CreateWindow("Zoomable Half-Colored Nodes",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1);

    // --- Load image ---
    SDL_Surface* surface = IMG_Load("switzerland.png");
    if (!surface) {
        SDL_Log("Failed to load image: %s", IMG_GetError());
        return -1;
    }

    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    GLint format = surface->format->BytesPerPixel == 4 ? GL_RGBA : GL_RGB;
    glTexImage2D(GL_TEXTURE_2D, 0, format, surface->w, surface->h, 0, format, GL_UNSIGNED_BYTE, surface->pixels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);

    int image_w = surface->w;
    int image_h = surface->h;
    SDL_FreeSurface(surface);

    SDL_SetWindowSize(window, image_w, image_h);

    // --- ImGui setup ---
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 130");

    // --- Nodes ---
    std::vector<Node> nodes = {
        {{150, 150}, false, IM_COL32(255, 0, 0, 255), IM_COL32(0, 255, 0, 255)},
        {{300, 250}, false, IM_COL32(0, 255, 255, 255), IM_COL32(255, 255, 0, 255)},
        {{500, 200}, false, IM_COL32(255, 0, 255, 255), IM_COL32(0, 255, 255, 255)},
        {{400, 400}, false, IM_COL32(255, 128, 0, 255), IM_COL32(0, 128, 255, 255)}
    };

    const float base_node_radius = 15.0f;

    float zoom = 1.0f;
    const float zoom_speed = 0.05f;
    ImVec2 origin(0, 0);

    bool is_panning = false;
    ImVec2 pan_start_mouse;
    ImVec2 pan_start_origin;

    bool done = false;
    SDL_Event event;

    while (!done) {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        int w, h;
        SDL_GetWindowSize(window, &w, &h);

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2((float)w, (float)h));
        ImGui::Begin("Map", nullptr,
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);

        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        ImVec2 mouse_pos = ImGui::GetIO().MousePos;

        // --- Center image if it doesn't fill the window ---
        float scaled_w = image_w * zoom;
        float scaled_h = image_h * zoom;
        if (scaled_w < w)
            origin.x = (w - scaled_w) / 2.0f;
        if (scaled_h < h)
            origin.y = (h - scaled_h) / 2.0f;

        ImVec2 img_min(origin.x, origin.y);
        ImVec2 img_max(origin.x + scaled_w, origin.y + scaled_h);
        draw_list->AddImage((void*)(intptr_t)tex, img_min, img_max);

        // --- SDL Events ---
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT)
                done = true;

            // Press Enter → resize window to image dimensions
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_RETURN) {
                SDL_SetWindowSize(window, (int)(image_w * zoom), (int)(image_h * zoom));
            }

            // Zoom
            if (event.type == SDL_MOUSEWHEEL) {
                ImVec2 map_before = {(mouse_pos.x - origin.x) / zoom,
                                     (mouse_pos.y - origin.y) / zoom};

                float realzoom = std::max((float)w / image_w, (float)h / image_h);
                if (event.wheel.y > 0) zoom += zoom_speed;
                if (event.wheel.y < 0) zoom -= zoom_speed;
                if (zoom < realzoom) zoom = realzoom;
                if (zoom > 4.0f) zoom = 4.0f;

                origin.x = mouse_pos.x - map_before.x * zoom;
                origin.y = mouse_pos.y - map_before.y * zoom;
            }
        }

        // --- Handle panning (Left Mouse) ---
        if (ImGui::IsWindowHovered()) {
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                is_panning = true;
                pan_start_mouse = mouse_pos;
                pan_start_origin = origin;
            }
            if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
                is_panning = false;

            if (is_panning && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
                ImVec2 delta(mouse_pos.x - pan_start_mouse.x,
                             mouse_pos.y - pan_start_mouse.y);
                origin = ImVec2(pan_start_origin.x + delta.x,
                                pan_start_origin.y + delta.y);
            }
        }

        // --- Click on nodes ---
        if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
            for (auto& node : nodes) {
                ImVec2 node_screen_pos = ImVec2(origin.x + node.pos.x * zoom,
                                                origin.y + node.pos.y * zoom);
                float node_radius = base_node_radius * zoom;
                if (IsPointInsideCircle(mouse_pos, node_screen_pos, node_radius))
                    node.marked = !node.marked;
            }
        }

        // --- Draw nodes (half-and-half) ---
        for (auto& node : nodes) {
            ImVec2 center(origin.x + node.pos.x * zoom, origin.y + node.pos.y * zoom);
            float r = base_node_radius * zoom;
            const int segments = 32;

            for (int i = 0; i < 2; ++i) {
                ImU32 col = (i == 0) ? node.colorA : node.colorB;
                float start_angle = i == 0 ? M_PI * 0.5f : -M_PI * 0.5f;
                float end_angle   = i == 0 ? M_PI * 1.5f : M_PI * 0.5f;

                std::vector<ImVec2> pts;
                pts.push_back(center);
                for (int j = 0; j <= segments; ++j) {
                    float a = start_angle + (end_angle - start_angle) * (float)j / segments;
                    pts.push_back(ImVec2(center.x + cosf(a) * r,
                                         center.y + sinf(a) * r));
                }
                draw_list->AddConvexPolyFilled(pts.data(), (int)pts.size(), col);
            }

            draw_list->AddCircle(center, r, IM_COL32(0, 0, 0, 255), 0, 2.0f);
        }

        ImGui::End();

        // --- Render ---
        ImGui::Render();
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
    IMG_Quit();
    SDL_Quit();

    return 0;
}
