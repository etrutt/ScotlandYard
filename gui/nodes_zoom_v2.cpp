#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <SDL2/SDL_image.h>
#include <vector>
#include <cmath>

// Simple node structure
struct Node {
    ImVec2 pos;
    bool marked = false;
};

// Distance check helper for clicking
bool IsPointInsideCircle(const ImVec2& point, const ImVec2& center, float radius) {
    float dx = point.x - center.x;
    float dy = point.y - center.y;
    return (dx * dx + dy * dy) <= radius * radius;
}

int main(int, char**) {
    //============================================
    //SDL, OpenGL initialization and image loading
    //============================================
    SDL_Init(SDL_INIT_VIDEO);
    IMG_Init(IMG_INIT_PNG);

    SDL_Window* window = SDL_CreateWindow("Zoomable Clickable Nodes",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1);


    //Load image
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

    //image dimensions
    int image_w = surface->w;
    int image_h = surface->h;
    SDL_FreeSurface(surface);

    //rescale Window
    SDL_SetWindowSize(window, image_w, image_h);

    //===========
    //ImGui setup
    //===========
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 130");


    // Initialize nodes
    std::vector<Node> nodes = {
    { { 206, 69 }, false },
    { { 521, 69 }, false },
    { { 646, 69 }, false },
    { { 773, 69 }, false },
    { { 1149, 69 }, false },
    { { 1275, 69 }, false },
    { { 1399, 69 }, false },
    { { 1209, 122 }, false },
    { { 143, 125 }, false },
    { { 269, 125 }, false },
    { { 583, 125 }, false },
    { { 646, 125 }, false },
    { { 709, 125 }, false },
    { { 835, 125 }, false },
    { { 960, 125 }, false },
    { { 1023, 125 }, false },
    { { 1399, 125 }, false },
    { { 899, 177 }, false },
    { { 962, 177 }, false },
    { { 80, 178 }, false },
    { { 395, 178 }, false },
    { { 206, 181 }, false },
    { { 520, 181 }, false },
    { { 646, 181 }, false },
    { { 772, 181 }, false },
    { { 1023, 181 }, false },
    { { 1086, 181 }, false },
    { { 1275, 181 }, false },
    { { 1462, 181 }, false },
    { { 1146, 182 }, false },
    { { 624, 212 }, false },
    { { 899, 233 }, false },
    { { 143, 234 }, false },
    { { 269, 234 }, false },
    { { 583, 234 }, false },
    { { 646, 234 }, false },
    { { 772, 234 }, false },
    { { 1023, 234 }, false },
    { { 1086, 234 }, false },
    { { 1149, 234 }, false },
    { { 1399, 234 }, false },
    { { 459, 237 }, false },
    { { 832, 237 }, false },
    { { 80, 290 }, false },
    { { 206, 290 }, false },
    { { 332, 290 }, false },
    { { 520, 290 }, false },
    { { 583, 290 }, false },
    { { 835, 290 }, false },
    { { 897, 290 }, false },
    { { 960, 290 }, false },
    { { 1023, 290 }, false },
    { { 1086, 290 }, false },
    { { 1149, 290 }, false },
    { { 1275, 290 }, false },
    { { 1462, 290 }, false },
    { { 456, 293 }, false },
    { { 143, 346 }, false },
    { { 269, 346 }, false },
    { { 332, 346 }, false },
    { { 395, 346 }, false },
    { { 457, 346 }, false },
    { { 520, 346 }, false },
    { { 583, 346 }, false },
    { { 646, 346 }, false },
    { { 772, 346 }, false },
    { { 835, 346 }, false },
    { { 960, 346 }, false },
    { { 1023, 346 }, false },
    { { 1086, 346 }, false },
    { { 1149, 346 }, false },
    { { 1275, 346 }, false },
    { { 1399, 346 }, false },
    { { 143, 402 }, false },
    { { 206, 402 }, false },
    { { 269, 402 }, false },
    { { 332, 402 }, false },
    { { 395, 402 }, false },
    { { 457, 402 }, false },
    { { 520, 402 }, false },
    { { 583, 402 }, false },
    { { 709, 402 }, false },
    { { 772, 402 }, false },
    { { 898, 402 }, false },
    { { 960, 402 }, false },
    { { 1023, 402 }, false },
    { { 1086, 402 }, false },
    { { 1149, 402 }, false },
    { { 1212, 402 }, false },
    { { 1275, 402 }, false },
    { { 1338, 402 }, false },
    { { 1462, 402 }, false },
    { { 323, 441 }, false },
    { { 80, 458 }, false },
    { { 143, 458 }, false },
    { { 206, 458 }, false },
    { { 269, 458 }, false },
    { { 395, 458 }, false },
    { { 520, 458 }, false },
    { { 583, 458 }, false },
    { { 646, 458 }, false },
    { { 835, 458 }, false },
    { { 960, 458 }, false },
    { { 1023, 458 }, false },
    { { 1086, 458 }, false },
    { { 1275, 458 }, false },
    { { 1399, 458 }, false },
    { { 1462, 458 }, false },
    { { 456, 460 }, false },
    { { 457, 514 }, false },
    { { 583, 514 }, false },
    { { 646, 514 }, false },
    { { 709, 514 }, false },
    { { 835, 514 }, false },
    { { 960, 514 }, false },
    { { 1086, 514 }, false },
    { { 1212, 514 }, false },
    { { 1275, 514 }, false },
    { { 1462, 514 }, false },
    { { 522, 516 }, false },
    { { 82, 567 }, false },
    { { 330, 567 }, false },
    { { 143, 569 }, false },
    { { 269, 569 }, false },
    { { 457, 569 }, false },
    { { 646, 569 }, false },
    { { 1023, 569 }, false },
    { { 1212, 569 }, false },
    { { 895, 571 }, false },
    { { 1083, 571 }, false },
    { { 1465, 623 }, false },
    { { 583, 624 }, false },
    { { 709, 624 }, false },
    { { 835, 624 }, false },
    { { 960, 624 }, false },
    { { 1023, 624 }, false },
    { { 1275, 624 }, false },
    { { 320, 646 }, false },
    { { 888, 665 }, false },
    { { 332, 680 }, false },
    { { 520, 680 }, false },
    { { 583, 680 }, false },
    { { 960, 680 }, false },
    { { 1086, 680 }, false },
    { { 1212, 680 }, false },
    { { 836, 683 }, false },
    { { 80, 736 }, false },
    { { 143, 736 }, false },
    { { 206, 736 }, false },
    { { 269, 736 }, false },
    { { 332, 736 }, false },
    { { 395, 736 }, false },
    { { 457, 736 }, false },
    { { 520, 736 }, false },
    { { 583, 736 }, false },
    { { 646, 736 }, false },
    { { 709, 736 }, false },
    { { 772, 736 }, false },
    { { 835, 736 }, false },
    { { 960, 736 }, false },
    { { 1023, 736 }, false },
    { { 1149, 736 }, false },
    { { 1275, 736 }, false },
    { { 1338, 736 }, false },
    { { 1462, 736 }, false },
    { { 206, 792 }, false },
    { { 269, 792 }, false },
    { { 395, 792 }, false },
    { { 646, 792 }, false },
    { { 709, 792 }, false },
    { { 772, 792 }, false },
    { { 835, 792 }, false },
    { { 960, 792 }, false },
    { { 1023, 792 }, false },
    { { 1149, 792 }, false },
    { { 1275, 792 }, false },
    { { 1399, 792 }, false },
    { { 1462, 792 }, false },
    { { 365, 826 }, false },
    { { 459, 846 }, false },
    { { 80, 848 }, false },
    { { 143, 848 }, false },
    { { 269, 848 }, false },
    { { 395, 848 }, false },
    { { 583, 848 }, false },
    { { 646, 848 }, false },
    { { 709, 848 }, false },
    { { 772, 848 }, false },
    { { 960, 848 }, false },
    { { 1023, 848 }, false },
    { { 1086, 848 }, false },
    { { 1212, 848 }, false },
    { { 1276, 901 }, false },
    { { 143, 904 }, false },
    { { 206, 904 }, false },
    { { 269, 904 }, false },
    { { 332, 904 }, false },
    { { 520, 904 }, false },
    { { 583, 904 }, false },
    { { 646, 904 }, false },
};

    const float base_node_radius = 5.0f;


    // Define Variables for Zoom / Pan
    float zoom = 1.0f;
    const float zoom_speed = 0.05f;
    ImVec2 origin(0, 0);

    bool is_panning = false;
    ImVec2 pan_start_mouse;
    ImVec2 pan_start_origin;

    int last_w = 0, last_h = 0;

    //==========
    // Main loop
    // =========
    bool done = false;
    SDL_Event event;
    while (!done) {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        // Get window size
        int w, h;
        SDL_GetWindowSize(window, &w, &h);

        // Recalculate zoom & center image if window resized
        double min_zoom = std::min((double)w / image_w, (double)h / image_h);
        if (zoom < min_zoom) zoom = min_zoom;

        if (w != last_w || h != last_h) {
            origin.x = (w - image_w * zoom) / 2.0f;
            origin.y = (h - image_h * zoom) / 2.0f;

            last_w = w;
            last_h = h;
        }

        // ImGui window
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2((float)w, (float)h));

        ImGui::Begin("Map", nullptr,
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);

        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        ImVec2 mouse_pos = ImGui::GetIO().MousePos;



        // Event handling
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);

            //Enter-key to rescale
            if (event.type == SDL_KEYDOWN) {
              if (event.key.keysym.sym == SDLK_RETURN) {
                int new_w = static_cast<int>(image_w * zoom);
                int new_h = static_cast<int>(image_h * zoom);
                SDL_SetWindowSize(window, new_w, new_h);

                // Center the image in the new window
                origin.x = (new_w - image_w * zoom) / 2.0f;
                origin.y = (new_h - image_h * zoom) / 2.0f;
              }
            }

            if (event.type == SDL_QUIT) done = true;

            //Mouse wheel for zoom
            if (event.type == SDL_MOUSEWHEEL) {
                ImVec2 map_before = ImVec2(
                    (mouse_pos.x - origin.x) / zoom,
                    (mouse_pos.y - origin.y) / zoom
                );

                if (event.wheel.y > 0) zoom += zoom_speed;
                if (event.wheel.y < 0) zoom -= zoom_speed;

                if (zoom < min_zoom) zoom = min_zoom;
                if (zoom > 4.0f) zoom = 4.0f;

                origin.x = mouse_pos.x - map_before.x * zoom;
                origin.y = mouse_pos.y - map_before.y * zoom;
            }
        }

        //Handle panning
        if (ImGui::IsWindowHovered()) {
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                is_panning = true;
                pan_start_mouse = mouse_pos;
                pan_start_origin = origin;
            }
            if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
                is_panning = false;

            if (is_panning && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
                ImVec2 delta = ImVec2(mouse_pos.x - pan_start_mouse.x,
                                      mouse_pos.y - pan_start_mouse.y);
                origin.x = pan_start_origin.x + delta.x;
                origin.y = pan_start_origin.y + delta.y;
            }
        }

        // --- Clamp origin to prevent moving image out of view ---
        origin.x = std::min(0.0f, std::max(origin.x, w - image_w * zoom));
        origin.y = std::min(0.0f, std::max(origin.y, h - image_h * zoom));

        // --- Handle clicks on nodes ---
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


        // Draw image
        ImVec2 img_min(origin.x, origin.y);
        ImVec2 img_max(origin.x + image_w * zoom, origin.y + image_h * zoom);
        draw_list->AddImage((void*)(intptr_t)tex, img_min, img_max);

        // Draw nodes
        for (auto& node : nodes) {
            ImVec2 node_screen_pos = ImVec2(origin.x + node.pos.x * zoom,
                                            origin.y + node.pos.y * zoom);
            float node_radius = base_node_radius * zoom;

            ImU32 color = node.marked ? IM_COL32(255, 50, 50, 255)
                                      : IM_COL32(0, 200, 255, 255);

            draw_list->AddCircleFilled(node_screen_pos, node_radius, color);
            draw_list->AddCircle(node_screen_pos, node_radius, IM_COL32(0, 0, 0, 255), 0, 2.0f);
        }

        ImGui::End();

        // Render
        ImGui::Render();
        glViewport(0, 0, w, h);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);

    IMG_Quit();
    SDL_Quit();

    return 0;
}






















/*

#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <SDL2/SDL_image.h>   // [NEW]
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
    IMG_Init(IMG_INIT_PNG);  // [NEW] Initialize SDL_image

    SDL_Window* window = SDL_CreateWindow("Zoomable Clickable Nodes",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1);

    // --- [NEW] Load image AFTER OpenGL is ready ---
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

    int image_w = surface->w;  // [NEW]
    int image_h = surface->h;  // [NEW]
    SDL_FreeSurface(surface);


    SDL_SetWindowSize(window, image_w, image_h);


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
    const float base_node_radius = 15.0f;

    // --- Zoom / Pan state ---
    float zoom = 1.0f;
    const float zoom_speed = 0.05f;
    ImVec2 origin(0, 0);

    // --- Panning state ---
    bool is_panning = false;
    ImVec2 pan_start_mouse;
    ImVec2 pan_start_origin;

    // --- Main loop ---
    bool done = false;
    SDL_Event event;
    while (!done) {

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        // --- [CHANGED] Get SDL window size and fix ImGui window to it ---
        int w, h;
        SDL_GetWindowSize(window, &w, &h);
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2((float)w, (float)h));

        ImGui::Begin("Scotland Yard Map", nullptr,
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);

        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        ImVec2 mouse_pos = ImGui::GetIO().MousePos;

        // --- [CHANGED] Draw background image affected by zoom and pan ---
        bool maxed_frame = (image_w * zoom <= w) && (image_h * zoom <= h);
        ImVec2 img_min(origin.x, origin.y);
        if (maxed_frame) {
         if(image_w * zoom <= w) img_min.x = 0.0;
         if(image_h * zoom <= h) img_min.y = 0.0;
        }
        ImVec2 img_max(origin.x + image_w * zoom, origin.y + image_h * zoom);
        if (maxed_frame) {
          if (image_w * zoom <= w) img_max.x = w;
          if (image_h * zoom <= h) img_max.y = h;
        }
        draw_list->AddImage((void*)(intptr_t)tex, img_min, img_max);




        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT)
                done = true;

            // Handle mouse wheel for zoom (mouse-centered)
            if (event.type == SDL_MOUSEWHEEL) {
                ImVec2 mouse_pos = ImGui::GetIO().MousePos;

                ImVec2 map_before = ImVec2(
                    (mouse_pos.x - origin.x) / zoom,
                    (mouse_pos.y - origin.y) / zoom
                );
                double realzoom = std::max((double)w / image_w, (double)h / image_h);
                if (event.wheel.y > 0) zoom += zoom_speed;
                if (event.wheel.y < 0) zoom -= zoom_speed;
                if (zoom < realzoom) zoom = realzoom;
                if (zoom > 4.0f) zoom = 4.0f;

                origin.x = mouse_pos.x - map_before.x * zoom;
                origin.y = mouse_pos.y - map_before.y * zoom;

                if (origin.x >= 0) origin.x = 0.0;
                if (origin.y >= 0) origin.y = 0.0;
                if (origin.x <= w - image_w * zoom) origin.x = w - image_w * zoom;
                if (origin.y <= h - image_h * zoom) origin.y = h - image_h * zoom;

            }
        }


        // --- Handle panning ---
        if (ImGui::IsWindowHovered()) {
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
                is_panning = true;
                pan_start_mouse = mouse_pos;
                pan_start_origin = origin;
                //if (img_max.x <= w) pan_start_mouse.x = 0.0;
                //if (img_max.y <= h) pan_start_mouse.y = 0.0;
            }
            if (ImGui::IsMouseReleased(ImGuiMouseButton_Right))
                is_panning = false;

            if (is_panning && ImGui::IsMouseDragging(ImGuiMouseButton_Right)) {
              ImVec2 delta = ImVec2(mouse_pos.x - pan_start_mouse.x,
                                      mouse_pos.y - pan_start_mouse.y);
              ImVec2 old_origin = origin;
              origin.x = pan_start_origin.x + delta.x;
              origin.y = pan_start_origin.y + delta.y;
              if (origin.x >= 0) origin.x = 0.0;
              if (origin.y >= 0) origin.y = 0.0;

              if (origin.x <= w - image_w * zoom) origin.x = w - image_w * zoom;
              if (origin.y <= h - image_h * zoom) origin.y = h - image_h * zoom;
            }
        }

        // --- Handle clicks on nodes ---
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

        // --- [CHANGED] Draw nodes with window-based scaling ---
        for (auto& node : nodes) {
            ImVec2 node_screen_pos = ImVec2(origin.x + node.pos.x * zoom,
                                            origin.y + node.pos.y * zoom);
            if (maxed_frame){
              node_screen_pos.x = node.pos.x * zoom;
              node_screen_pos.y = node.pos.y * zoom;
            }

            float node_radius = base_node_radius * zoom * ((float)h / 600.0f);  // scales with window height

            ImU32 color = node.marked ? IM_COL32(255, 50, 50, 255)   // Red if selected
                                      : IM_COL32(0, 200, 255, 255);  // Cyan if not selected

            draw_list->AddCircleFilled(node_screen_pos, node_radius, color);
            draw_list->AddCircle(node_screen_pos, node_radius, IM_COL32(0, 0, 0, 255), 0, 2.0f);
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
    glDeleteTextures(1, &tex);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);

    IMG_Quit();  // [NEW]
    SDL_Quit();

    return 0;
}

*/
