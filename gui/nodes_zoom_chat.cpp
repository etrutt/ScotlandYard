#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <SDL2/SDL_image.h>
#include <vector>
#include <cmath>
#include <string>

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
    {{206, 69}, false },
    {{1149, 402}, false},
    {{ 520, 680}, false},
    {{395, 792}, false},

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

      // Define layout sizes
      float chat_width = w / 4.0; // width of chat panel
      float map_width = (float)w - chat_width;

      // Recalculate zoom & center image if window resized
      double min_zoom = std::min((double)w / image_w, (double)h / image_h);
      if (zoom < min_zoom) zoom = min_zoom;

      if (w != last_w || h != last_h) {
        //origin.x = (w - image_w * zoom) / 2.0f;
        //origin.y = (h - image_h * zoom) / 2.0f;
        origin.x = (map_width - image_w * zoom) / 2.0f;
        origin.y = (h - image_h * zoom) / 2.0f;


        last_w = w;
        last_h = h;
      }




      // === Map Panel ===
      ImGui::SetNextWindowPos(ImVec2(0, 0));
      ImGui::SetNextWindowSize(ImVec2(map_width, (float)h));
      ImGui::Begin("Map", nullptr,
                   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);


      ImDrawList* draw_list = ImGui::GetWindowDrawList();
      ImVec2 mouse_pos = ImGui::GetIO().MousePos;



      // Event handling
      while (SDL_PollEvent(&event)) {
        ImGui_ImplSDL2_ProcessEvent(&event);

        // //Enter-key to rescale
        // if (event.type == SDL_KEYDOWN) {
        //   if (event.key.keysym.sym == SDLK_RETURN) {
        //     int new_w = static_cast<int>(image_w * zoom);
        //     int new_h = static_cast<int>(image_h * zoom);
        //     SDL_SetWindowSize(window, new_w, new_h);

        //     // Center the image in the new window
        //     origin.x = (new_w - image_w * zoom) / 2.0f;
        //     origin.y = (new_h - image_h * zoom) / 2.0f;
        //   }
        // }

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

          // Keep image within map area horizontally, full height vertically
          origin.x = std::min(0.0f, std::max(origin.x, map_width - image_w * zoom));
          origin.y = std::min(0.0f, std::max(origin.y, h - image_h * zoom));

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
      //origin.x = std::min(0.0f, std::max(origin.x, w - image_w * zoom));
      //origin.y = std::min(0.0f, std::max(origin.y, h - image_h * zoom));

      origin.x = std::min(0.0f, std::max(origin.x, map_width - image_w * zoom));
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


      // ==========================
      // Chat Panel
      // ==========================
      ImGui::SetNextWindowPos(ImVec2(map_width, 0));
      ImGui::SetNextWindowSize(ImVec2(chat_width, (float)h* 3/5));
      ImGui::Begin("Chat", nullptr,
                   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

      static std::vector<std::string> messages;
      static char input_buf[256] = "";

      ImGui::BeginChild("ChatHistory", ImVec2(0, -ImGui::GetFrameHeightWithSpacing()), true);
      for (const auto& msg : messages)
        ImGui::TextWrapped("%s", msg.c_str());
      if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
        ImGui::SetScrollHereY(1.0f);
      ImGui::EndChild();

      ImGui::Separator();
      ImGui::PushItemWidth(-ImGui::GetFrameHeightWithSpacing() - 10);
      bool enter_pressed = ImGui::InputText("##ChatInput", input_buf, IM_ARRAYSIZE(input_buf),
                                            ImGuiInputTextFlags_EnterReturnsTrue);
      ImGui::SameLine();
      if (ImGui::Button("Send") || enter_pressed) {
        if (strlen(input_buf) > 0) {
          messages.push_back(std::string("You: ") + input_buf);
          input_buf[0] = '\0';
        }
      }
      ImGui::PopItemWidth();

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
