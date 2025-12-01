#include "main_game_frame.hpp"

// Include necessary headers for implementation
#include <SDL.h>
#include <SDL_image.h> // For IMG_Load
#include <SDL_opengl.h> // For GLuint, glGenTextures, etc.
#include <algorithm> // For std::min and std::max
#include <cmath>
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl2.h"

// enum class TicketType { Bus, S_Bahn, Intercity, Halbtax, Generalabonnement };
namespace {
    std::string ticketTypeToString(TicketType type) {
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

void MainFrame::updateGameState(const GameState &state) { m_gameState = state; }

void MainFrame::updateMessages(const ChatEntry &entry) { m_messages.push_back(std::move(entry)); }

MainFrame::MainFrame(const std::string &image_path, Client *client) : client_(client) {
    // Initialize chat buffer
    m_input_buf[0] = '\0';


    // 2. Load Ticket Icons from assets/ folder
    // We assume assets are relative to the working directory
    m_ticket_textures["Bus"] = loadTextureFromFile("../assets/Bus.png");
    m_ticket_textures["SBahn"] = loadTextureFromFile("../assets/SBahn.png");
    m_ticket_textures["IC"] = loadTextureFromFile("../assets/IC.png");
    m_ticket_textures["GA"] = loadTextureFromFile("../assets/GA.png");
    m_ticket_textures["HalbTax"] = loadTextureFromFile("../assets/HalbTax.png");


    // Load the map texture
    if (!loadMapTexture(image_path)) {
        SDL_Log("Failed to load texture: %s", image_path.c_str());
        // Handle error appropriately (e.g., throw exception or set error state)
    }
    m_nodes = {
        {{2575.0f, 1020.0f}, false},
        {{1838.0f, 1274.0f}, false},
        {{1551.0f, 1282.0f}, false},
        {{1707.0f, 1468.0f}, false},
        {{1391.0f, 838.0f}, false},
        {{1074.0f, 959.0f}, false},
        {{1060.0f, 1041.0f}, false},
        {{2549.0f, 895.0f}, false},
        {{1668.0f, 1410.0f}, false},
        {{1907.0f, 1203.0f}, false},
        {{1618.0f, 1241.0f}, false},
        {{1558.0f, 1357.0f}, false},
        {{1816.0f, 1549.0f}, false},
        {{1543.0f, 703.0f}, false},
        {{1407.0f, 904.0f}, false},
        {{1319.0f, 875.0f}, false},
        {{1112.0f, 1053.0f}, false},
        {{2488.0f, 948.0f}, false},
        {{2212.0f, 1263.0f}, false},
        {{1664.0f, 1273.0f}, false},
        {{1874.0f, 1102.0f}, false},
        {{1775.0f, 1475.0f}, false},
        {{1610.0f, 1407.0f}, false},
        {{1916.0f, 1385.0f}, false},
        {{1689.0f, 718.0f}, false},
        {{1754.0f, 808.0f}, false},
        {{1923.0f, 785.0f}, false},
        {{1533.0f, 955.0f}, false},
        {{1146.0f, 968.0f}, false},
        {{1049.0f, 1129.0f}, false},
        {{2448.0f, 994.0f}, false},
        {{2090.0f, 1165.0f}, false},
        {{1785.0f, 1094.0f}, false},
        {{1853.0f, 939.0f}, false},
        {{1940.0f, 1275.0f}, false},
        {{1899.0f, 1043.0f}, false},
        {{1735.0f, 1313.0f}, false},
        {{1787.0f, 722.0f}, false},
        {{1646.0f, 909.0f}, false},
        {{1488.0f, 850.0f}, false},
        {{1373.0f, 1214.0f}, false},
        {{1135.0f, 1246.0f}, false},
        {{2307.0f, 864.0f}, false},
        {{2345.0f, 960.0f}, false},
        {{2184.0f, 809.0f}, false},
        {{2332.0f, 1052.0f}, false},
        {{2072.0f, 1006.0f}, false},
        {{2031.0f, 1101.0f}, false},
        {{1761.0f, 989.0f}, false},
        {{1552.0f, 1034.0f}, false},
        {{1896.0f, 991.0f}, false},
        {{1493.0f, 1128.0f}, false},
        {{2040.0f, 540.0f}, false},
        {{1885.0f, 1153.0f}, false},
        {{1224.0f, 1236.0f}, false},
        {{1086.0f, 1389.0f}, false},
        {{2060.0f, 750.0f}, false},
        {{1843.0f, 691.0f}, false},
        {{2026.0f, 661.0f}, false},
        {{2202.0f, 915.0f}, false},
        {{2099.0f, 863.0f}, false},
        {{1971.0f, 935.0f}, false},
        {{2348.0f, 1138.0f}, false},
        {{1896.0f, 898.0f}, false},
        {{1994.0f, 1115.0f}, false},
        {{1600.0f, 935.0f}, false},
        {{1769.0f, 1216.0f}, false},
        {{2207.0f, 1099.0f}, false},
        {{2034.0f, 1049.0f}, false},
        {{1341.0f, 1038.0f}, false},
        {{1051.0f, 1286.0f}, false},
        {{971.0f, 1555.0f}, false},
        {{2157.0f, 518.0f}, false},
        {{1979.0f, 566.0f}, false},
        {{1884.0f, 525.0f}, false},
        {{1941.0f, 857.0f}, false},
        {{1726.0f, 440.0f}, false},
        {{2239.0f, 783.0f}, false},
        {{1840.0f, 829.0f}, false},
        {{1942.0f, 694.0f}, false},
        {{1741.0f, 894.0f}, false},
        {{1403.0f, 731.0f}, false},
        {{1306.0f, 908.0f}, false},
        {{1777.0f, 1042.0f}, false},
        {{1789.0f, 904.0f}, false},
        {{1134.0f, 1427.0f}, false},
        {{1226.0f, 1541.0f}, false},
        {{1060.0f, 1482.0f}, false},
        {{1005.0f, 1149.0f}, false},
        {{841.0f, 1549.0f}, false},
        {{759.0f, 1467.0f}, false},
        {{2061.0f, 452.0f}, false},
        {{1774.0f, 544.0f}, false},
        {{1923.0f, 347.0f}, false},
        {{1699.0f, 407.0f}, false},
        {{1828.0f, 340.0f}, false},
        {{2098.0f, 575.0f}, false},
        {{1731.0f, 600.0f}, false},
        {{1525.0f, 773.0f}, false},
        {{1576.0f, 1164.0f}, false},
        {{1097.0f, 918.0f}, false},
        {{1329.0f, 965.0f}, false},
        {{1750.0f, 1027.0f}, false},
        {{964.0f, 1332.0f}, false},
        {{854.0f, 1358.0f}, false},
        {{868.0f, 1241.0f}, false},
        {{750.0f, 1252.0f}, false},
        {{810.0f, 1270.0f}, false},
        {{1795.0f, 472.0f}, false},
        {{1756.0f, 312.0f}, false},
        {{1586.0f, 502.0f}, false},
        {{1424.0f, 806.0f}, false},
        {{565.0f, 816.0f}, false},
        {{837.0f, 1084.0f}, false},
        {{996.0f, 1280.0f}, false},
        {{751.0f, 1393.0f}, false},
        {{965.0f, 1237.0f}, false},
        {{709.0f, 1204.0f}, false},
        {{989.0f, 1055.0f}, false},
        {{1368.0f, 437.0f}, false},
        {{1634.0f, 514.0f}, false},
        {{1402.0f, 400.0f}, false},
        {{1439.0f, 679.0f}, false},
        {{1518.0f, 391.0f}, false},
        {{771.0f, 771.0f}, false},
        {{825.0f, 1195.0f}, false},
        {{845.0f, 1485.0f}, false},
        {{302.0f, 1388.0f}, false},
        {{697.0f, 1122.0f}, false},
        {{1029.0f, 510.0f}, false},
        {{568.0f, 870.0f}, false},
        {{716.0f, 1085.0f}, false},
        {{921.0f, 1190.0f}, false},
        {{759.0f, 1212.0f}, false},
        {{944.0f, 1073.0f}, false},
        {{610.0f, 890.0f}, false},
        {{1524.0f, 508.0f}, false},
        {{1414.0f, 579.0f}, false},
        {{853.0f, 756.0f}, false},
        {{619.0f, 1158.0f}, false},
        {{512.0f, 1026.0f}, false},
        {{402.0f, 1073.0f}, false},
        {{462.0f, 1018.0f}, false},
        {{1109.0f, 455.0f}, false},
        {{1199.0f, 593.0f}, false},
        {{1400.0f, 504.0f}, false},
        {{1597.0f, 418.0f}, false},
        {{1535.0f, 613.0f}, false},
        {{1318.0f, 517.0f}, false},
        {{1362.0f, 660.0f}, false},
        {{1301.0f, 745.0f}, false},
        {{1493.0f, 655.0f}, false},
        {{1107.0f, 865.0f}, false},
        {{707.0f, 739.0f}, false},
        {{939.0f, 862.0f}, false},
        {{789.0f, 884.0f}, false},
        {{1045.0f, 1013.0f}, false},
        {{510.0f, 1107.0f}, false},
        {{618.0f, 1000.0f}, false},
        {{393.0f, 1177.0f}, false},
        {{534.0f, 976.0f}, false},
        {{884.0f, 543.0f}, false},
        {{1288.0f, 449.0f}, false},
        {{1480.0f, 459.0f}, false},
        {{1176.0f, 660.0f}, false},
        {{1318.0f, 601.0f}, false},
        {{1140.0f, 741.0f}, false},
        {{1072.0f, 800.0f}, false},
        {{871.0f, 860.0f}, false},
        {{938.0f, 1036.0f}, false},
        {{611.0f, 951.0f}, false},
        {{578.0f, 1085.0f}, false},
        {{477.0f, 1144.0f}, false},
        {{543.0f, 1146.0f}, false},
        {{1105.0f, 681.0f}, false},
        {{1000.0f, 718.0f}, false},
        {{1138.0f, 512.0f}, false},
        {{999.0f, 689.0f}, false},
        {{1073.0f, 539.0f}, false},
        {{1263.0f, 895.0f}, false},
        {{1236.0f, 655.0f}, false},
        {{1201.0f, 407.0f}, false},
        {{1350.0f, 465.0f}, false},
        {{911.0f, 810.0f}, false},
        {{885.0f, 932.0f}, false},
        {{674.0f, 877.0f}, false},
        {{854.0f, 921.0f}, false},
        {{430.0f, 1216.0f}, false},
        {{831.0f, 604.0f}, false},
        {{737.0f, 697.0f}, false},
        {{817.0f, 491.0f}, false},
        {{986.0f, 593.0f}, false},
        {{1373.0f, 768.0f}, false},
        {{1482.0f, 731.0f}, false},
        {{960.0f, 515.0f}, false},
        {{1063.0f, 602.0f}, false},
        {{940.0f, 667.0f}, false},
        {{733.0f, 932.0f}, false},
        {{700.0f, 987.0f}, false},
    };

   /* int w = window_width;
    int h = window_height;

    // Layout split
    float chat_width = std::min(450.0f, std::max(w / 4.0f, 300.0f));
    float map_width = (float) w - chat_width;
    */
    for(int i = 0; i < m_nodes.size();++i){
        m_nodes[i].pos[0] *= 0.5;
        m_nodes[i].pos[1] *= 0.5;
    }
    // Initialize nodes (from original code)
    // Initialize nodes with the new Map Editor coordinates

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
                if (isPointInsideCircle(local_mouse, node_screen, node_radius)) {
                    node.marked = !node.marked;
                    clicked_on_node = true;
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
                         ImGuiWindowFlags_NoCollapse);

    // Handle all mouse interactions (zoom, pan, click)
    handleMapControls(map_width, map_height, min_zoom);

    ImDrawList *draw_list = ImGui::GetWindowDrawList();

    // --- Draw image ---
    ImVec2 img_min(m_origin.x, m_origin.y);
    ImVec2 img_max(m_origin.x + m_image_w * m_zoom, m_origin.y + m_image_h * m_zoom);
    draw_list->AddImage((void *) (intptr_t) m_textureID, img_min, img_max);

    // --- Draw nodes ---
    for (const auto &node: m_nodes) {
        ImVec2 node_screen_pos = ImVec2(m_origin.x + node.pos.x * m_zoom, m_origin.y + node.pos.y * m_zoom);
        float node_radius = m_base_node_radius * m_zoom;

        ImU32 color = node.marked ? IM_COL32(255, 50, 50, 255) // Red
                                  : IM_COL32(0, 200, 255, 255); // Blue

        draw_list->AddCircleFilled(node_screen_pos, node_radius, color);
        draw_list->AddCircle(node_screen_pos, node_radius, IM_COL32(0, 0, 0, 255), 0, 2.0f);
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
            ImGui::TextWrapped("(You): %s", msg.text.c_str());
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
    ImGui::PushItemWidth(-ImGui::GetFrameHeightWithSpacing() - 10);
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
    ImGui::PopItemWidth();

    ImGui::End();
}

void MainFrame::drawTicketCounter(float counter_width, float counter_height, float counter_pos_x) {
    ImGui::SetNextWindowPos(ImVec2(counter_pos_x, counter_height * 3.0f / 5.0f));
    ImGui::SetNextWindowSize(ImVec2(counter_width, counter_height * 2.0f / 5.0f));

    ImGui::Begin("Player Tickets", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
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

        // 1. Draw Player Name
        if (player.id == m_gameState.currentPlayerId && player.id == m_localPlayerId) {
            ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "You: %s", player.name.c_str());
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "active");
        } else if (player.id == m_localPlayerId)
            ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "You: %s", player.name.c_str());
        else if (player.id == m_gameState.currentPlayerId) {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "%s", player.name.c_str());
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "active");
        } else
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "%s", player.name.c_str());

        // 2. Check if they have an inventory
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
                    GLuint texID = m_ticket_textures[label];
                    if (texID)
                        ImGui::Image((void *) (intptr_t) texID, ImVec2(20, 20));

                    ImGui::SameLine();

                    // Draw Count (Accessing the map inside TicketInventory)
                    // Note: Ensure TicketInventory has a public map or 'at' method.
                    // Standard approach: inventory.tickets.at(type)
                    int count = 0;
                    if (inventory.tickets.count(type))
                        count = inventory.tickets.at(type);
                    ImGui::PushFont(numberfont);
                    ImGui::Text("%d", count);
                    ImGui::PopFont();
                };

                // Draw the 3 main types
                drawTicker("Bus", TicketType::Bus);
                drawTicker("SBahn", TicketType::S_Bahn); // "SBahn" usually maps to Underground
                drawTicker("IC", TicketType::Intercity); // "IC" usually maps to Taxi

                if (player.role == PlayerRole::MisterX) {
                    drawTicker("HalbTax", TicketType::Halbtax);
                    drawTicker("GA", TicketType::Generalabonnement);
                }

                ImGui::EndTable();
            }
        }
        ImGui::Separator();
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
    float icon_size = 45.0f;
    float padding = 10.0f;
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
        GLuint texID = m_ticket_textures[label];
        if (texID) {
            draw_list->AddImage((void *) (intptr_t) texID, ImVec2(current_x, start_y),
                                ImVec2(current_x + icon_size, start_y + icon_size));
        }

        // Get Count
        int count = 0;
        if (inventory.tickets.count(type)) {
            count = inventory.tickets.at(type);
        }
        std::string countText = std::to_string(count);

        // Calculate Text Position
        ImGui::PushFont(numberfont);
        ImVec2 textSize = ImGui::CalcTextSize(countText.c_str());
        ImGui::PopFont();

        float text_x = current_x + (icon_size - textSize.x) * 0.5f;
        float text_y = start_y + icon_size;

        // FIX: Pass 0.0f as the font size. ImGui will use the font's native size.
        if (numberfont) {
            // draw_list->AddText(numberfont, 0.0f, ImVec2(text_x + 1, text_y + 1), IM_COL32(0, 0, 0, 200),
            // countText.c_str()); // Shadow
            draw_list->AddText(numberfont, 0.0f, ImVec2(text_x, text_y), IM_COL32(0, 0, 0, 255),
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
