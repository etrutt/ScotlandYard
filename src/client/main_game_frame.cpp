#include "main_game_frame.hpp"

// Include necessary headers for implementation
#include <SDL.h>
#include <SDL_image.h> // For IMG_Load
#include <SDL_opengl.h> // For GLuint, glGenTextures, etc.
#include <algorithm> // For std::min and std::max
#include <cmath>
#include <unordered_set>
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl2.h"

std::vector<ImVec4> detective_color_float = {
        ImVec4(0.2f, 0.9f, 1.0f, 0.8f), // Cyan
        ImVec4(1.0f, 0.5f, 0.9f, 0.8f), // Magenta
        ImVec4(0.8f, 0.4f, 0.9f, 0.8f), // Purple
        ImVec4(0.3f, 0.3f, 1.0f, 0.8f), // Blue
        ImVec4(0.3f, 1.0f, 0.4f, 0.8f), // Green
        ImVec4(1.0f, 0.8f, 0.3f, 0.8f), // Yellow
};


// enum class TicketType { Bus, S_Bahn, Intercity, Halbtax, Generalabonnement };
namespace {
    std::string ticketTypeToStringloc(TicketType type) {
        switch (type) {
            case TicketType::Bus:
                return "Bus";
            case TicketType::S_Bahn:
                return "SBahn";
            case TicketType::Intercity:
                return "IC";
            case TicketType::Halbtax:
                return "HalbTax";
            case TicketType::Generalabonnement:
                return "GA";
            default:
                return "Bus";
        }
    }
} // namespace


void MainFrame::updateGameState(const GameState &state) {
    m_gameState = state;
    m_selectedTicket.reset();
}

void MainFrame::updateMessages(const ChatEntry &entry) { m_messages.push_back(std::move(entry)); }

MainFrame::MainFrame(const std::string &image_path, Client *client) : client_(client) {
    // Initialize chat buffer
    m_input_buf[0] = '\0';


    // 2. Load Ticket Icons from assets/ folder
    // We assume assets are relative to the working directory
    m_ticket_textures["Bus"] = loadTextureFromFile("../assets/PostAuto.png");
    m_ticket_textures["SBahn"] = loadTextureFromFile("../assets/SBahn.png");
    m_ticket_textures["IC"] = loadTextureFromFile("../assets/IC.png");
    m_ticket_textures["GA"] = loadTextureFromFile("../assets/BlackSBB.png");
    m_ticket_textures["HalbTax"] = loadTextureFromFile("../assets/HalbTax_purple.png");


    // Load the map texture
    if (!loadMapTexture(image_path)) {
        SDL_Log("Failed to load texture: %s", image_path.c_str());
        // Handle error appropriately (e.g., throw exception or set error state)
    }
    // 5. Initialize Nodes directly into the vector
    // Format: { {x, y}, index, marked }
    m_nodes = {
            // Node 0 (Dummy entry to align index 1 to Node 1)

            {{456.0f, 251.0f}, 1, false},    {{596.0f, 214.0f}, 2, false},    {{665.0f, 195.0f}, 3, false},
            {{753.0f, 190.0f}, 4, false},    {{987.0f, 180.0f}, 5, false},    {{1051.0f, 230.0f}, 6, false},
            {{1085.0f, 218.0f}, 7, false},   {{408.0f, 246.0f}, 8, false},    {{507.0f, 256.0f}, 9, false},
            {{611.0f, 252.0f}, 10, false},   {{641.0f, 224.0f}, 11, false},   {{694.0f, 214.0f}, 12, false},
            {{799.0f, 220.0f}, 13, false},   {{853.0f, 164.0f}, 14, false},   {{907.0f, 162.0f}, 15, false},
            {{1019.0f, 216.0f}, 16, false},  {{1092.0f, 249.0f}, 17, false},  {{350.0f, 362.0f}, 18, false},
            {{423.0f, 278.0f}, 19, false},   {{556.0f, 239.0f}, 20, false},   {{535.0f, 282.0f}, 21, false},
            {{675.0f, 284.0f}, 22, false},   {{728.0f, 243.0f}, 23, false},   {{823.0f, 252.0f}, 24, false},
            {{867.0f, 264.0f}, 25, false},   {{897.0f, 215.0f}, 26, false},   {{946.0f, 255.0f}, 27, false},
            {{1003.0f, 250.0f}, 28, false},  {{1044.0f, 270.0f}, 29, false},  {{1086.0f, 284.0f}, 30, false},
            {{350.0f, 391.0f}, 31, false},   {{408.0f, 302.0f}, 32, false},   {{484.0f, 291.0f}, 33, false},
            {{601.0f, 294.0f}, 34, false},   {{677.0f, 322.0f}, 35, false},   {{706.0f, 326.0f}, 36, false},
            {{752.0f, 283.0f}, 37, false},   {{846.0f, 290.0f}, 38, false},   {{889.0f, 280.0f}, 39, false},
            {{962.0f, 310.0f}, 40, false},   {{994.0f, 300.0f}, 41, false},   {{1061.0f, 312.0f}, 42, false},
            {{268.0f, 422.0f}, 43, false},   {{395.0f, 340.0f}, 44, false},   {{459.0f, 372.0f}, 45, false},
            {{495.0f, 329.0f}, 46, false},   {{560.0f, 334.0f}, 47, false},   {{620.0f, 352.0f}, 48, false},
            {{728.0f, 354.0f}, 49, false},   {{775.0f, 322.0f}, 50, false},   {{868.0f, 330.0f}, 51, false},
            {{916.0f, 316.0f}, 52, false},   {{971.0f, 348.0f}, 53, false},   {{1007.0f, 337.0f}, 54, false},
            {{1024.0f, 322.0f}, 55, false},  {{1153.0f, 412.0f}, 56, false},  {{313.0f, 428.0f}, 57, false},
            {{423.0f, 368.0f}, 58, false},   {{458.0f, 405.0f}, 59, false},   {{500.0f, 374.0f}, 60, false},
            {{523.0f, 399.0f}, 61, false},   {{576.0f, 357.0f}, 62, false},   {{626.0f, 420.0f}, 63, false},
            {{674.0f, 411.0f}, 64, false},   {{678.0f, 365.0f}, 65, false},   {{737.0f, 395.0f}, 66, false},
            {{818.0f, 369.0f}, 67, false},   {{877.0f, 369.0f}, 68, false},   {{937.0f, 365.0f}, 69, false},
            {{1013.0f, 378.0f}, 70, false},  {{1079.0f, 378.0f}, 71, false},  {{1110.0f, 390.0f}, 72, false},
            {{266.0f, 454.0f}, 73, false},   {{308.0f, 450.0f}, 74, false},   {{377.0f, 408.0f}, 75, false},
            {{451.0f, 444.0f}, 76, false},   {{468.0f, 489.0f}, 77, false},   {{541.0f, 419.0f}, 78, false},
            {{585.0f, 416.0f}, 79, false},   {{641.0f, 447.0f}, 80, false},   {{707.0f, 458.0f}, 81, false},
            {{731.0f, 441.0f}, 82, false},   {{790.0f, 415.0f}, 83, false},   {{848.0f, 402.0f}, 84, false},
            {{880.0f, 397.0f}, 85, false},   {{947.0f, 422.0f}, 86, false},   {{1017.0f, 439.0f}, 87, false},
            {{1048.0f, 447.0f}, 88, false},  {{1074.0f, 424.0f}, 89, false},  {{1098.0f, 444.0f}, 90, false},
            {{1153.0f, 466.0f}, 91, false},  {{262.0f, 503.0f}, 92, false},   {{296.0f, 519.0f}, 93, false},
            {{372.0f, 479.0f}, 94, false},   {{424.0f, 515.0f}, 95, false},   {{509.0f, 494.0f}, 96, false},
            {{539.0f, 483.0f}, 97, false},   {{579.0f, 469.0f}, 98, false},   {{617.0f, 475.0f}, 99, false},
            {{685.0f, 494.0f}, 100, false},  {{754.0f, 468.0f}, 101, false},  {{836.0f, 433.0f}, 102, false},
            {{891.0f, 427.0f}, 103, false},  {{903.0f, 449.0f}, 104, false},  {{1125.0f, 519.0f}, 105, false},
            {{1183.0f, 482.0f}, 106, false}, {{1293.0f, 467.0f}, 107, false}, {{1085.0f, 535.0f}, 108, false},
            {{555.0f, 542.0f}, 109, false},  {{600.0f, 497.0f}, 110, false},  {{600.0f, 546.0f}, 111, false},
            {{647.0f, 520.0f}, 112, false},  {{712.0f, 520.0f}, 113, false},  {{761.0f, 505.0f}, 114, false},
            {{796.0f, 456.0f}, 115, false},  {{954.0f, 471.0f}, 116, false},  {{998.0f, 516.0f}, 117, false},
            {{894.0f, 473.0f}, 118, false},  {{1189.0f, 549.0f}, 119, false}, {{172.0f, 569.0f}, 120, false},
            {{226.0f, 532.0f}, 121, false},  {{345.0f, 548.0f}, 122, false},  {{469.0f, 539.0f}, 123, false},
            {{513.0f, 544.0f}, 124, false},  {{667.0f, 552.0f}, 125, false},  {{796.0f, 531.0f}, 126, false},
            {{847.0f, 498.0f}, 127, false},  {{933.0f, 603.0f}, 128, false},  {{941.0f, 527.0f}, 129, false},
            {{615.0f, 564.0f}, 130, false},  {{684.0f, 574.0f}, 131, false},  {{730.0f, 564.0f}, 132, false},
            {{871.0f, 615.0f}, 133, false},  {{883.0f, 518.0f}, 134, false},  {{1031.0f, 540.0f}, 135, false},
            {{1094.0f, 564.0f}, 136, false}, {{416.0f, 578.0f}, 137, false},  {{580.0f, 604.0f}, 138, false},
            {{635.0f, 596.0f}, 139, false},  {{770.0f, 562.0f}, 140, false},  {{866.0f, 574.0f}, 141, false},
            {{911.0f, 543.0f}, 142, false},  {{967.0f, 546.0f}, 143, false},  {{177.0f, 680.0f}, 144, false},
            {{210.0f, 584.0f}, 145, false},  {{387.0f, 564.0f}, 146, false},  {{419.0f, 651.0f}, 147, false},
            {{433.0f, 610.0f}, 148, false},  {{511.0f, 586.0f}, 149, false},  {{529.0f, 608.0f}, 150, false},
            {{559.0f, 677.0f}, 151, false},  {{591.0f, 652.0f}, 152, false},  {{627.0f, 630.0f}, 153, false},
            {{673.0f, 596.0f}, 154, false},  {{742.0f, 594.0f}, 155, false},  {{794.0f, 602.0f}, 156, false},
            {{801.0f, 644.0f}, 157, false},  {{905.0f, 638.0f}, 158, false},  {{877.0f, 719.0f}, 159, false},
            {{1077.0f, 605.0f}, 160, false}, {{1061.0f, 573.0f}, 161, false}, {{1206.0f, 572.0f}, 162, false},
            {{381.0f, 668.0f}, 163, false},  {{495.0f, 638.0f}, 164, false},  {{523.0f, 673.0f}, 165, false},
            {{604.0f, 682.0f}, 166, false},  {{669.0f, 622.0f}, 167, false},  {{663.0f, 671.0f}, 168, false},
            {{709.0f, 644.0f}, 169, false},  {{879.0f, 675.0f}, 170, false},  {{1219.0f, 654.0f}, 171, false},
            {{923.0f, 705.0f}, 172, false},  {{1086.0f, 645.0f}, 173, false}, {{1127.0f, 622.0f}, 174, false},
            {{1170.0f, 606.0f}, 175, false}, {{342.0f, 644.0f}, 176, false},  {{370.0f, 594.0f}, 177, false},
            {{429.0f, 671.0f}, 178, false},  {{490.0f, 673.0f}, 179, false},  {{481.0f, 735.0f}, 180, false},
            {{558.0f, 700.0f}, 181, false},  {{568.0f, 737.0f}, 182, false},  {{606.0f, 698.0f}, 183, false},
            {{651.0f, 727.0f}, 184, false},  {{801.0f, 675.0f}, 185, false},  {{886.0f, 779.0f}, 186, false},
            {{959.0f, 637.0f}, 187, false},  {{1002.0f, 639.0f}, 188, false}, {{358.0f, 713.0f}, 189, false},
            {{386.0f, 739.0f}, 190, false},  {{470.0f, 700.0f}, 191, false},  {{407.0f, 774.0f}, 192, false},
            {{521.0f, 738.0f}, 193, false},  {{462.0f, 797.0f}, 194, false},  {{556.0f, 769.0f}, 195, false},
            {{605.0f, 733.0f}, 196, false},  {{603.0f, 779.0f}, 197, false},  {{968.0f, 675.0f}, 198, false},
            {{924.0f, 803.0f}, 199, false},
    };
    /* int w = window_width;
     int h = window_height;

     // Layout split
     float chat_width = std::min(450.0f, std::max(w / 4.0f, 300.0f));
     float map_width = (float) w - chat_width;
     */
}

MainFrame::~MainFrame() {
    // Clean up the OpenGL texture
    if (m_textureID != 0) {
        glDeleteTextures(1, &m_textureID);
    }
}

GLuint MainFrame::loadTextureFromFile(const std::string &path) {
    SDL_Surface *surface = IMG_Load(path.c_str());
    if (!surface) {
        SDL_Log("Failed to load image: %s. Error: %s", path.c_str(), IMG_GetError());
        return 0;
    }

    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    GLint format = (surface->format->BytesPerPixel == 4) ? GL_RGBA : GL_RGB;
    glTexImage2D(GL_TEXTURE_2D, 0, format, surface->w, surface->h, 0, format, GL_UNSIGNED_BYTE, surface->pixels);

    // Set texture parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Clean up
    glBindTexture(GL_TEXTURE_2D, 0);
    SDL_FreeSurface(surface);

    return textureID;
}

bool MainFrame::loadMapTexture(const std::string &path) {
    // Load image using SDL_image
    SDL_Surface *surface = IMG_Load(path.c_str());
    if (!surface) {
        SDL_Log("Failed to load image: %s", IMG_GetError());
        return false;
    }

    // Get image properties
    m_image_w = surface->w;
    m_image_h = surface->h;

    // Create OpenGL texture
    glGenTextures(1, &m_textureID);
    glBindTexture(GL_TEXTURE_2D, m_textureID);

    GLint format = surface->format->BytesPerPixel == 4 ? GL_RGBA : GL_RGB;
    glTexImage2D(GL_TEXTURE_2D, 0, format, m_image_w, m_image_h, 0, format, GL_UNSIGNED_BYTE, surface->pixels);

    // Set texture parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Clean up
    glBindTexture(GL_TEXTURE_2D, 0);
    SDL_FreeSurface(surface);

    return true;
}

bool MainFrame::isPointInsideCircle(const ImVec2 &point, const ImVec2 &center, float radius) const {
    float dx = point.x - center.x;
    float dy = point.y - center.y;
    return (dx * dx + dy * dy) <= radius * radius;
}

void MainFrame::Draw(int window_width, int window_height) {
    int w = window_width;
    int h = window_height;

    // Layout split
    float chat_width = std::min(450.0f, std::max(w / 4.0f, 300.0f));
    float map_width = (float) w - chat_width;

    // Compute minimum zoom so the image always fits in map area
    double min_zoom = std::max((double) map_width / m_image_w, (double) h / m_image_h);
    if (m_zoom < min_zoom)
        m_zoom = min_zoom;

    // Recenter image if window resized
    if (w != m_last_w || h != m_last_h) {
        m_origin.x = (map_width - m_image_w * m_zoom) / 2.0f;
        m_origin.y = (h - m_image_h * m_zoom) / 2.0f;
        m_last_w = w;
        m_last_h = h;
    }

    // Draw panels
    drawMapPanel(map_width, (float) h, min_zoom);
    drawOwnTickets(map_width, (float) h);
    drawChatPanel(chat_width, (float) h, map_width);
    drawTicketCounter(chat_width, (float) h, map_width);


    // // --- NEW: Draw Mr. X Log ---
    // // Width: 200px, Height: 40% of screen, Position: Left of Chat (which starts at map_width)
    // float mrx_table_width = 220.0f;
    // float mrx_table_height = (float)h * 0.4f;

    // // We pass 'map_width' as the 'right_offset' because the chat starts exactly there.
    // // The function calculates (right_offset - table_width).
    // drawMrXTable(mrx_table_width, mrx_table_height, map_width);
    drawMrXTable(&m_showMrXLog);

}


void MainFrame::handleMapControls(float map_width, float map_height, double min_zoom) {
    ImGuiIO &io = ImGui::GetIO();
    ImVec2 mouse_pos = io.MousePos;
    ImVec2 map_window_pos = ImGui::GetWindowPos();

    // Convert to local coordinates (inside Map window)
    ImVec2 local_mouse = {mouse_pos.x - map_window_pos.x, mouse_pos.y - map_window_pos.y};

    if (ImGui::IsWindowHovered()) {
        // === Handle zoom (identical logic to your working SDL example) ===
        if (io.MouseWheel != 0.0f) {
            ImVec2 map_before = {(local_mouse.x - m_origin.x) / m_zoom, (local_mouse.y - m_origin.y) / m_zoom};

            // Apply zoom increment (fixed step, not proportional)
            if (io.MouseWheel > 0)
                m_zoom += m_zoom_speed;
            if (io.MouseWheel < 0)
                m_zoom -= m_zoom_speed;

            // Clamp zoom to stay within min_zoom..4.0
            if (m_zoom < min_zoom)
                m_zoom = min_zoom;
            if (m_zoom > 4.0)
                m_zoom = 4.0;

            // Recenter around mouse
            m_origin.x = local_mouse.x - map_before.x * m_zoom;
            m_origin.y = local_mouse.y - map_before.y * m_zoom;

            // Keep map within view area
            m_origin.x = std::min(0.0f, std::max(m_origin.x, map_width - m_image_w * m_zoom));
            m_origin.y = std::min(0.0f, std::max(m_origin.y, map_height - m_image_h * m_zoom));
        }

        // === Node clicks ===
        bool clicked_on_node = false;
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            for (auto &node: m_nodes) {
                ImVec2 node_screen = {m_origin.x + node.pos.x * m_zoom, m_origin.y + node.pos.y * m_zoom};
                float node_radius = m_base_node_radius * m_zoom;
                if (isPointInsideCircle(local_mouse, node_screen, node_radius) && m_selectedTicket) {
                    client_->submitMove(m_selectedTicket.value(), node.index);
                    clicked_on_node = true;
                    if (doublemove_ > 0)
                        doublemove_--;
                    break;
                }
            }
        }

        // === Handle panning ===
        if (!clicked_on_node && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            m_is_panning = true;
            m_pan_start_mouse = local_mouse;
            m_pan_start_origin = m_origin;
        }

        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
            m_is_panning = false;

        if (m_is_panning && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            ImVec2 delta = {local_mouse.x - m_pan_start_mouse.x, local_mouse.y - m_pan_start_mouse.y};
            m_origin.x = m_pan_start_origin.x + delta.x;
            m_origin.y = m_pan_start_origin.y + delta.y;
        }
    }

    // Final clamp (ensure map visible)
    m_origin.x = std::min(0.0f, std::max(m_origin.x, map_width - m_image_w * m_zoom));
    m_origin.y = std::min(0.0f, std::max(m_origin.y, map_height - m_image_h * m_zoom));
}


void MainFrame::drawMapPanel(float map_width, float map_height, double min_zoom) {
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(map_width, map_height));
    ImGui::Begin("Map", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                         ImGuiWindowFlags_NoCollapse); // | ImGuiWindowFlags_NoBringToFrontOnFocus);

    // Handle all mouse interactions (zoom, pan, click)
    handleMapControls(map_width, map_height, min_zoom);

    ImDrawList *draw_list = ImGui::GetWindowDrawList();

    // --- Draw image ---
    ImVec2 img_min(m_origin.x, m_origin.y);
    ImVec2 img_max(m_origin.x + m_image_w * m_zoom, m_origin.y + m_image_h * m_zoom);
    draw_list->AddImage((void *) (intptr_t) m_textureID, img_min, img_max);


    // --- Draw nodes ---
    auto playerIt = std::find_if(m_gameState.players.begin(), m_gameState.players.end(),
                                 [&](const PlayerInfo &p) { return p.id == m_localPlayerId; });
    int currentNode = playerIt->position;
    std::vector<MapGraph::Connection> available_with = m_gameState.map.getConnections(currentNode);
    std::unordered_set<int> available_nodes;
    if (m_selectedTicket) {
        for (const auto &conn: available_with) {
            if (conn.via == m_selectedTicket.value() || m_selectedTicket.value() == TicketType::Generalabonnement) {
                available_nodes.insert(conn.destination);
            }
        }
    }


    std::vector<ImU32> detective_color_int;

    for (const auto &col: detective_color_float) {
        detective_color_int.push_back(ImGui::ColorConvertFloat4ToU32(col));
    }

    for (auto &node: m_nodes) {
        ImVec2 node_screen_pos = ImVec2(m_origin.x + node.pos.x * m_zoom, m_origin.y + node.pos.y * m_zoom);
        float node_radius = m_base_node_radius * m_zoom;
        if (m_gameState.currentPlayerId == m_localPlayerId && m_selectedTicket) {
            if (available_nodes.find(node.index) != available_nodes.end()) {
                node.marked = true;
            } else {
                node.marked = false;
            }
        } else {
            node.marked = false;
        }

        ImU32 nodeFillColor = node.marked ? IM_COL32(255, 50, 50, 255) // Red (Reachable)
                                          : IM_COL32(255, 255, 255, 255); // Blue (Default)

        // 2. DRAW THE BASE NODE
        draw_list->AddCircleFilled(node_screen_pos, node_radius, nodeFillColor);
        draw_list->AddCircle(node_screen_pos, node_radius, IM_COL32(0, 0, 0, 255), 0, 0.5f); // Node Border

        // 3. DRAW HALOS FOR PLAYERS
        // We use a dynamic radius so if multiple people are on one node, the rings stack outward
        float halo_gap = 2.0f * m_zoom; // Gap between node and halo
        float halo_thickness = 3.0f * m_zoom; // How thick the ring is
        float current_halo_radius = node_radius + halo_gap;


        for (auto &player: m_gameState.players) {
            if (player.position == node.index) {
                if (player.role == PlayerRole::Detective) {
                    draw_list->AddCircle(node_screen_pos, current_halo_radius, detective_color_int.at(player.id), 0,
                                         halo_thickness);
                } else if (player.id == m_localPlayerId) {
                    draw_list->AddCircle(node_screen_pos, current_halo_radius, IM_COL32(0, 0, 0, 160), 0,
                                         halo_thickness);
                } else if (m_gameState.isRevealRound) {
                    draw_list->AddCircle(node_screen_pos, current_halo_radius, IM_COL32(0, 0, 0, 160), 0,
                                         halo_thickness);
                }
            }
        }
    }
    ImGui::End();
}

void MainFrame::drawChatPanel(float chat_width, float chat_height, float chat_pos_x) {
    ImGui::SetNextWindowPos(ImVec2(chat_pos_x, 0));
    ImGui::SetNextWindowSize(ImVec2(chat_width, chat_height * 3.0f / 5.0f)); // 3/5 height
    ImGui::Begin("Chat", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

    // Chat history
    ImGui::BeginChild("ChatHistory", ImVec2(0, -ImGui::GetFrameHeightWithSpacing()), true);
    for (const auto &msg: m_messages) {
        if (msg.senderId == client_->getPlayerId()) {
            ImGui::PushTextWrapPos();
            ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "You: %s", msg.text.c_str());
            ImGui::PopTextWrapPos();
        } else if (msg.senderId == -1) {
            // ErrorMsg
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
            ImGui::TextWrapped("%s: %s", msg.senderName.c_str(), msg.text.c_str());
            ImGui::PopStyleColor();
        } else {
            ImGui::TextWrapped("%s: %s", msg.senderName.c_str(), msg.text.c_str());
        }
    }
    // Auto-scroll
    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) {
        ImGui::SetScrollHereY(1.0f);
    }
    ImGui::EndChild();

    ImGui::Separator();

    // Chat input
    ImGui::PushItemWidth(-ImGui::GetFrameHeightWithSpacing() - 25);
    bool enter_pressed = ImGui::InputText("##ChatInput", m_input_buf, IM_ARRAYSIZE(m_input_buf),
                                          ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    if (ImGui::Button("Send") || enter_pressed) {
        if (strlen(m_input_buf) > 0) {
            client_->sendChat(m_input_buf);
            m_input_buf[0] = '\0'; // Clear buffer
        }
        ImGui::SetKeyboardFocusHere(-1); // Refocus input text
    }

    ImGui::SameLine();
    if (ImGui::Button("Tracker")) {
        m_showMrXLog = !m_showMrXLog; // Toggle the window
    }

    ImGui::PopItemWidth();

    ImGui::End();
}

void MainFrame::drawTicketCounter(float counter_width, float counter_height, float counter_pos_x) {
    ImGui::SetNextWindowPos(ImVec2(counter_pos_x, counter_height * 3.0f / 5.0f));
    ImGui::SetNextWindowSize(ImVec2(counter_width, counter_height * 2.0f / 5.0f));

    ImGui::Begin("Player Tickets", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
                         ImGuiWindowFlags_NoTitleBar);
    ImGui::Separator();

    // If no players yet, show waiting text
    if (m_gameState.players.empty()) {
        ImGui::TextColored(ImVec4(1, 1, 0, 1), "Waiting for game start...");
        ImGui::End();
        return;
    }

    ImGui::BeginChild("InventoryList");

    // Loop through all players in the state
    for (const auto &player: m_gameState.players) {

        bool isActive = (player.id == m_gameState.currentPlayerId);

        // 1. Setup Background Color
        // Green if active, Transparent if not.
        if (isActive) {
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.6f, 0.6f, 0.6f, 0.5f));
        } else {
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        }

        // 2. Create a Child frame for this player's row
        // Using a unique ID ensures ImGui tracks the state correctly
        std::string childId = "Row_" + std::to_string(player.id);

        // Height ~65-70 is usually enough for the Name + Icon Table
        if (ImGui::BeginChild(childId.c_str(), ImVec2(0, 65), true, ImGuiWindowFlags_None)) {

            // 3. Draw Player Name
            // Distinguish "You" vs others
            if (player.role == PlayerRole::MisterX) {
                if (player.id == m_localPlayerId) {
                    ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "Mister %s (You)", player.name.c_str());
                } else {
                    ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "Mister %s", player.name.c_str());
                }
            } else {
                if (player.id == m_localPlayerId) {
                    ImGui::TextColored(detective_color_float.at(player.id), "Detective %s (You)", player.name.c_str());
                } else {
                    ImGui::TextColored(detective_color_float.at(player.id), "Detective %s", player.name.c_str());
                }
            }

            // 4. Draw Ticket Inventory Table
            if (m_gameState.ticketInventories.count(player.id)) {
                const auto &inventory = m_gameState.ticketInventories.at(player.id);

                // Create a table for icons
                if (ImGui::BeginTable(("Inv" + std::to_string(player.id)).c_str(), 5)) {

                    for (int i = 0; i < 5; i++)
                        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 50.0f);

                    // Helper lambda to draw one ticket type
                    auto drawTicker = [&](const std::string &label, TicketType type) {
                        ImGui::TableNextColumn();

                        // Draw Icon
                        if (m_ticket_textures.count(label)) {
                            GLuint texID = m_ticket_textures[label];
                            if (texID)
                                ImGui::Image((void *) (intptr_t) texID, ImVec2(20, 20));
                        }

                        ImGui::SameLine();

                        // Draw Count
                        int count = inventory.tickets.at(type);

                        ImGui::PushFont(numberfont);
                        ImGui::Text("%d", count);
                        ImGui::PopFont();
                    };

                    // Draw the ticket types
                    drawTicker("Bus", TicketType::Bus);
                    drawTicker("SBahn", TicketType::S_Bahn);
                    drawTicker("IC", TicketType::Intercity);

                    if (player.role == PlayerRole::MisterX) {
                        drawTicker("HalbTax", TicketType::Halbtax);
                        drawTicker("GA", TicketType::Generalabonnement);
                    }

                    ImGui::EndTable();
                }
            }
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();
    }
    ImGui::EndChild();
    ImGui::End();
}


void MainFrame::drawOwnTickets(float map_width, float map_height) {
    // 1. Safety Checks
    if (m_gameState.players.empty())
        return;
    if (m_gameState.ticketInventories.find(m_localPlayerId) == m_gameState.ticketInventories.end())
        return;

    const auto &inventory = m_gameState.ticketInventories.at(m_localPlayerId);

    // 2. Determine Role
    auto it = std::find_if(m_gameState.players.begin(), m_gameState.players.end(),
                           [&](const PlayerInfo &p) { return p.id == m_localPlayerId; });
    if (it == m_gameState.players.end())
        return;
    bool isMisterX = (it->role == PlayerRole::MisterX);

    // 3. Configuration
    float icon_size = 60.0f;
    float padding = 15.0f;
    float text_height = 20.0f;

    int num_tickets = 3;
    if (isMisterX)
        num_tickets += 2;

    float total_width = (num_tickets * icon_size) + ((num_tickets - 1) * padding);
    float total_height = icon_size + text_height;

    // 4. Calculate Position
    ImVec2 viewportPos = ImGui::GetMainViewport()->Pos;
    float start_x = viewportPos.x + map_width - total_width - 20.0f;
    float start_y = viewportPos.y + map_height - total_height - 20.0f;

    // 5. Draw to Foreground
    ImDrawList *draw_list = ImGui::GetForegroundDrawList();

    float current_x = start_x;

    auto drawSlot = [&](const std::string &label, TicketType type) {
        // Draw Icon
        ImVec2 iconMin(current_x, start_y);
        ImVec2 iconMax(current_x + icon_size, start_y + icon_size);

        std::string buttonId = "ticket_btn_" + label;

        ImGui::SetCursorScreenPos(iconMin);
        ImGui::InvisibleButton(buttonId.c_str(), ImVec2(icon_size, icon_size));

        ImVec2 mouse = ImGui::GetMousePos();
        bool clicked = ImGui::IsMouseClicked(0);

        int alpha = 255;

        if (doublemove_ > 0 && type == TicketType::Halbtax)
            alpha = 100;

        if (m_selectedTicket && m_selectedTicket.value() != type)
            alpha = 100;

        if (inventory.tickets.at(type) == 0)
            alpha = 100;

        ImU32 pictureColor = IM_COL32(255, 255, 255, alpha);
        int rounding = 10.0f;

        GLuint texID = m_ticket_textures[label];
        if (texID) {
            draw_list->AddImageRounded((void *) (intptr_t) texID, iconMin, iconMax, ImVec2(0, 0), ImVec2(1, 1),
                                       pictureColor, rounding);
        }

        if (clicked && mouse.x >= iconMin.x && mouse.x <= iconMax.x && mouse.y >= iconMin.y && mouse.y <= iconMax.y &&
            m_localPlayerId == m_gameState.currentPlayerId) {
            if (m_selectedTicket && m_selectedTicket.value() == type) {
                // Deselect
                if (m_selectedTicket.value() == TicketType::Halbtax) {
                    client_->submitDoubleMove();
                    doublemove_ = 2;
                }
                m_selectedTicket.reset();
            } else if (inventory.tickets.at(type) != 0 && doublemove_ == 0) {
                m_selectedTicket = type;
            } else if (inventory.tickets.at(type) != 0 && type != TicketType::Halbtax) {
                m_selectedTicket = type;
            }
        }

        int count = inventory.tickets.at(type);


        std::string countText = std::to_string(count);

        // Calculate Text Position
        ImGui::PushFont(numberfont);
        ImVec2 textSize = ImGui::CalcTextSize(countText.c_str());
        ImGui::PopFont();

        float text_x = current_x + (icon_size - textSize.x) * 0.5f;
        float text_y = start_y + icon_size;

        ImU32 color = IM_COL32(0, 0, 0, 255);
        // FIX: Pass 0.0f as the font size. ImGui will use the font's native size.
        if (numberfont) {
            // draw_list->AddText(numberfont, 0.0f, ImVec2(text_x + 1, text_y + 1), IM_COL32(0, 0, 0, 200),
            // countText.c_str()); // Shadow
            draw_list->AddText(numberfont, 0.0f, ImVec2(text_x, text_y), color,
                               countText.c_str()); // Text
        }

        current_x += icon_size + padding;
    };

    drawSlot("Bus", TicketType::Bus);
    drawSlot("SBahn", TicketType::S_Bahn);
    drawSlot("IC", TicketType::Intercity);

    if (isMisterX) {
        drawSlot("HalbTax", TicketType::Halbtax);
        drawSlot("GA", TicketType::Generalabonnement);
    }
}









void MainFrame::drawMrXTable(bool* p_open) {
    if (!*p_open) return; // Do not draw if the window is closed

    // 1. Position & Size:
    // We remove the fixed "Upper Right" position.
    // We set a default size and center it once, then let the user drag it.
    ImGui::SetNextWindowSize(ImVec2(200, 550), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));

    // Styling: Dark background
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.1f, 0.1f, 0.1f, 0.95f));

    // Pass p_open to Begin() so it renders a Close (X) button automatically
    if (ImGui::Begin("Mister X Tracker", p_open, ImGuiWindowFlags_NoCollapse)) {

        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Mister X Moves");
        ImGui::Separator();

        // 2. Define Reveal Rounds
        const std::unordered_set<int> reveal_rounds = {3, 8, 13, 18, 24};

        // Table: Only 2 Columns now ("No." and "Ticket")
        if (ImGui::BeginTable("LogTable", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersOuter)) {
            ImGui::TableSetupColumn("No.", ImGuiTableColumnFlags_WidthFixed, 30.0f);
            ImGui::TableSetupColumn("Ticket", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableHeadersRow();

            // 3. Iterate 1 to 24 (Fixed Board Slots)
            const auto& history = m_gameState.travelLog.entries();
            int double_move_brackets = 0; // Tracks the Double Move highlighting

            for (int i = 0; i < 24; ++i) {
                ImGui::TableNextRow();
                int turn_num = i + 1;

                // Check if this move has happened yet
                bool has_move = (i < history.size());

                // Get ticket if available, otherwise use a dummy value
                auto ticket = has_move ? history[i].ticket : (TicketType)-1;

                // --- A. Background Coloring ---
                bool isReveal = reveal_rounds.count(turn_num);

                if (isReveal) {
                    // Red for Reveal Rounds
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, IM_COL32(80, 0, 0, 200));
                } else if (double_move_brackets > 0 && has_move) {
                    // Purple for moves INSIDE a Double Move chain
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, IM_COL32(60, 20, 70, 150));
                }

                // --- B. Turn Number ---
                ImGui::TableSetColumnIndex(0);
                ImGui::TextDisabled("%02d", turn_num);

                // --- C. Ticket Icon ---
                ImGui::TableSetColumnIndex(1);

                if (has_move) {
                    // Update Double Move Logic
                    if (ticket == TicketType::Halbtax) {
                        double_move_brackets = 2; // Trigger for NEXT 2 moves
                    } else if (double_move_brackets > 0) {
                        double_move_brackets--;
                    }

                    // Display Icon
                    std::string label = ticketTypeToStringloc(ticket);
                    if (m_ticket_textures.count(label)) {
                        ImGui::Image((void*)(intptr_t)m_ticket_textures[label], ImVec2(25, 25));
                    } else {
                        ImGui::Text("%s", label.c_str());
                    }
                }
                // If no move yet, the cell remains empty, but the row exists.
            }
            ImGui::EndTable();
        }
    }
    ImGui::End();
    ImGui::PopStyleColor();
}















// void MainFrame::drawMrXTable(float table_width, float table_height, float right_offset) {
//     // 1. Position: Top Right, immediately to the left of the Chat Panel
//     ImGui::SetNextWindowPos(ImVec2(right_offset - table_width, 0));
//     ImGui::SetNextWindowSize(ImVec2(table_width, table_height));

//     // Styling: Dark semi-transparent background for "Spy" aesthetic
//     ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.1f, 0.1f, 0.1f, 0.85f));
//     ImGui::Begin("Mr. X Log", nullptr,
//                  ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
//                  ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);

//     // Header
//     ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Mister X Tracker");
//     ImGui::Separator();

//     ImGui::BeginChild("MoveLog", ImVec2(0, 0), false, ImGuiWindowFlags_AlwaysVerticalScrollbar);

//     // 2. Define Reveal Rounds (Standard Scotland Yard rules)
//     const std::unordered_set<int> reveal_rounds = {3, 8, 13, 18, 24};

//     if (ImGui::BeginTable("LogTable", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY)) {
//         // Column setup
//         ImGui::TableSetupColumn("No.", ImGuiTableColumnFlags_WidthFixed, 30.0f);
//         ImGui::TableSetupColumn("Ticket", ImGuiTableColumnFlags_WidthFixed, 40.0f);
//         ImGui::TableSetupColumn("Info", ImGuiTableColumnFlags_WidthStretch);
//         ImGui::TableHeadersRow();

//         // 3. Iterate through History
//         // Note: Ensure m_gameState has a vector<TicketType> mrXMoveHistory;
//         int turn_index = 1;

//         // We track if we are currently inside a "Double Move" sequence to visualize brackets
//         int double_move_brackets = 0;

//         for (const auto& entry: m_gameState.travelLog.entries()) {
//             ImGui::TableNextRow();

//             auto ticket = entry.ticket;

//             // --- A. Reveal Round Highlight ---
//             bool isReveal = reveal_rounds.count(turn_index);
//             if (isReveal) {
//                 // Highlight row red
//                 ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, IM_COL32(80, 0, 0, 200));
//             } else if (double_move_brackets > 0) {
//                  // Highlight double move parts in subtle purple
//                 ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, IM_COL32(50, 20, 50, 150));
//             }

//             // --- B. Turn Number ---
//             ImGui::TableSetColumnIndex(0);
//             ImGui::TextDisabled("%02d", turn_index);

//             // --- C. Ticket Icon ---
//             ImGui::TableSetColumnIndex(1);
//             std::string label = ticketTypeToStringloc(ticket);

//             // Special handling for Double Move (HalbTax)
//             // If the ticket is Halbtax, we don't increment the turn counter immediately in some variants,
//             // but usually, it is logged as a move.
//             // Here we treat it as a trigger that highlights the NEXT two moves.
//             if (ticket == TicketType::Halbtax) {
//                 double_move_brackets = 2; // The next 2 entries are part of this
//             } else if (double_move_brackets > 0) {
//                 double_move_brackets--;
//             }

//             if (m_ticket_textures.count(label)) {
//                 // Draw Icon
//                 ImGui::Image((void*)(intptr_t)m_ticket_textures[label], ImVec2(25, 25));
//             } else {
//                 ImGui::Text("?");
//             }

//             // --- D. Info / Reveal Text ---
//             ImGui::TableSetColumnIndex(2);
//             if (ticket == TicketType::Halbtax) {
//                  ImGui::TextColored(ImVec4(0.8f, 0.4f, 1.0f, 1.0f), "Double Move");
//             } else if (isReveal) {
//                 ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "REVEAL");
//             } else if (ticket == TicketType::Generalabonnement) {
//                 ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Black Ticket");
//             }

//             turn_index++;
//         }
//         ImGui::EndTable();

//         // Auto-scroll to bottom if new move arrives
//         if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) {
//             ImGui::SetScrollHereY(1.0f);
//         }
//     }
//     ImGui::EndChild();
//     ImGui::End();
//     ImGui::PopStyleColor();
// }
