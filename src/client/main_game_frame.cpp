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
#include "shared/ticket_inventory.hpp"

#include "map_data.hpp"

std::vector<ImVec4> detective_color_float = {
        ImVec4(0.2f, 0.9f, 1.0f, 1.0f), // Cyan
        ImVec4(1.0f, 0.5f, 0.9f, 1.0f), // Magenta
        ImVec4(0.8f, 0.4f, 0.9f, 1.0f), // Purple
        ImVec4(0.3f, 0.3f, 1.0f, 1.0f), // Blue
        ImVec4(0.3f, 1.0f, 0.4f, 1.0f), // Green
        ImVec4(1.0f, 0.8f, 0.3f, 1.0f), // Yellow
};


void MainFrame::updateGameState(const GameState &state) {
    m_gameState = state;
    m_selectedTicket.reset();
}

void MainFrame::updateMessages(const ChatEntry &entry) {
    m_messages.push_back(std::move(entry));
    size_t newIndex = m_messages.size() - 1;
    if (m_messages.back().senderId == -1) {
        m_lastErrorIndex = newIndex;
    } else if (m_messages.back().senderId == -2) {
        m_lastHelpIndex = newIndex;
    }
}

MainFrame::MainFrame(const std::string &image_path, Client *client, GameEdition finalEdition) : client_(client) {
    // Initialize Map
    m_map_.set_GameEdition(finalEdition);
    // Initialize chat buffer
    m_input_buf[0] = '\0';


    // 2. Load Ticket Icons from assets/ folder
    // We assume assets are relative to the working directory
    GameEdition gameEdition = client->getTempEdition();
    if (gameEdition == GameEdition::SWISS) {
        m_ticket_textures["Bus"] = loadTextureFromFile("../assets/swiss/PostAuto.png");
        m_ticket_textures["SBahn"] = loadTextureFromFile("../assets/swiss/SBahn.png");
        m_ticket_textures["IC"] = loadTextureFromFile("../assets/swiss/IC.png");
        m_ticket_textures["GA"] = loadTextureFromFile("../assets/swiss/BlackSBB.png");
        m_ticket_textures["HalbTax"] = loadTextureFromFile("../assets/swiss/HalbTax_purple.png");
    } else {
        m_ticket_textures["Bus"] = loadTextureFromFile("../assets/london/TAXI.png");
        m_ticket_textures["SBahn"] = loadTextureFromFile("../assets/london/BUS.png");
        m_ticket_textures["IC"] = loadTextureFromFile("../assets/london/UNDERGROUND.png");
        m_ticket_textures["GA"] = loadTextureFromFile("../assets/london/BLACK.png");
        m_ticket_textures["HalbTax"] = loadTextureFromFile("../assets/london/DOUBLE.png");
    }


    // Load the map texture
    if (!loadMapTexture(image_path)) {
        SDL_Log("Failed to load texture: %s", image_path.c_str());
        // Handle error appropriately (e.g., throw exception or set error state)
    }
    // 5. Initialize Nodes directly into the vector

    if (finalEdition == GameEdition::SWISS) {
        m_base_node_radius = 10.0f;
        m_nodes = GetSwitzerlandMapNodes();
    } else {
        m_base_node_radius = 21.0f;
        m_nodes = GetOriginalMapNodes();
    }

    // just safety if less than 3 players play
    if (client->getPlayerList().size() > 2)
        first_double_used = 1;
}

MainFrame::~MainFrame() {
    // Clean up the OpenGL texturd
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
    drawTicketCounterandLog(chat_width, (float) h, map_width);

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


void MainFrame::centerMapOnPlayer(float map_width, float map_height) {
    // 1. Find the local player in the game state
    auto playerIt = std::find_if(m_gameState.players.begin(), m_gameState.players.end(),
                                 [&](const PlayerInfo &p) { return p.id == m_localPlayerId; });

    if (playerIt == m_gameState.players.end())
        return;

    // 2. Find the coordinate of the node the player is currently on
    // We iterate m_nodes because the vector index might not strictly match the Node ID
    auto nodeIt =
            std::find_if(m_nodes.begin(), m_nodes.end(), [&](const Node &n) { return n.index == playerIt->position; });

    if (nodeIt != m_nodes.end()) {
        // 3. Calculate the new origin to center this node
        // Formula: CenterScreen - (NodePos * Zoom)
        m_origin.x = (map_width * 0.5f) - (nodeIt->pos.x * m_zoom);
        m_origin.y = (map_height * 0.5f) - (nodeIt->pos.y * m_zoom);

        // 4. Clamp the values so we don't pan past the edge of the image
        // (Reusing the same logic from handleMapControls)
        m_origin.x = std::min(0.0f, std::max(m_origin.x, map_width - m_image_w * m_zoom));
        m_origin.y = std::min(0.0f, std::max(m_origin.y, map_height - m_image_h * m_zoom));
    }
}


void MainFrame::drawMapPanel(float map_width, float map_height, double min_zoom) {
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(map_width, map_height));
    ImGui::Begin("Map", nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |

                         ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus);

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
    std::vector<MapGraph::Connection> available_with = m_map_.getConnections(currentNode);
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
        GameEdition edition = m_map_.get_GameEdition();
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

        ImU32 nodeFillColor;
        if (node.marked) {
            nodeFillColor = IM_COL32(255, 50, 50, 255);
        } else if (edition == GameEdition::ORIGINAL) {
            nodeFillColor = IM_COL32(255, 255, 255, 0);
        } else {
            nodeFillColor = IM_COL32(255, 255, 255, 255);
        }

        // 2. DRAW THE BASE NODE
        draw_list->AddCircleFilled(node_screen_pos, node_radius, nodeFillColor);
        if (edition == GameEdition::SWISS || node.marked) {
            draw_list->AddCircle(node_screen_pos, node_radius, IM_COL32(0, 0, 0, 255), 0, 0.5f); // Node Border
        }
        if (numberfont && edition == GameEdition::SWISS) {
            std::string id_str = std::to_string(node.index);

            float dynamicFontSize = node_radius * 1.1f;
            ImVec2 textSize = numberfont->CalcTextSizeA(dynamicFontSize, FLT_MAX, 0.0f, id_str.c_str());

            ImVec2 textPos;
            textPos.x = node_screen_pos.x - (textSize.x * 0.5f);
            textPos.y = node_screen_pos.y - (textSize.y * 0.5f);

            draw_list->AddText(numberfont, dynamicFontSize, textPos, IM_COL32(0, 0, 0, 255), id_str.c_str());
        }

        // 3. DRAW HALOS FOR PLAYERS
        // We use a dynamic radius so if multiple people are on one node, the rings stack outward

        float halo_gap;
        if (edition == GameEdition::SWISS) {
            halo_gap = 6.0f * m_zoom;
        } else {
            halo_gap = 4.0f * m_zoom;
        } // Gap between node and halo
        float halo_thickness = 11.0f * m_zoom;
        float current_halo_radius = node_radius + halo_gap;


        for (auto &player: m_gameState.players) {
            if (player.position == node.index) {
                if (player.role == PlayerRole::Detective) {
                    draw_list->AddCircle(node_screen_pos, current_halo_radius, detective_color_int.at(player.id), 0,
                                         halo_thickness);
                } else if (player.id == m_localPlayerId) {
                    draw_list->AddCircle(node_screen_pos, current_halo_radius, IM_COL32(0, 0, 0, 255), 0,
                                         halo_thickness);
                } else if (m_gameState.isRevealRound) {
                    draw_list->AddCircle(node_screen_pos, current_halo_radius, IM_COL32(0, 0, 0, 255), 0,
                                         halo_thickness);
                }
            }
        }

        if (!node.name.empty() && m_zoom > 0.6f) {
            ImGui::PushFont(regularfont);

            ImVec2 textSize = ImGui::CalcTextSize(node.name.c_str());

            ImVec2 textPos;
            textPos.x = node_screen_pos.x - (textSize.x * 0.5f);
            // Position Y: Center Y - Radius - TextHeight - Small Padding
            textPos.y = node_screen_pos.y - node_radius - textSize.y - (5.0f * m_zoom);

            // Optional: Draw a semi-transparent black box behind text for readability
            float boxPad = 3.0f;
            draw_list->AddRectFilled(ImVec2(textPos.x - boxPad, textPos.y - boxPad),
                                     ImVec2(textPos.x + textSize.x + boxPad, textPos.y + textSize.y + boxPad),
                                     IM_COL32(0, 0, 0, 180), // Black background with 180 alpha
                                     4.0f // Rounded corners
            );

            // Draw the text itself
            draw_list->AddText(textPos, IM_COL32(255, 255, 255, 255), node.name.c_str());

            ImGui::PopFont();
        }
    }

    // === NEW: Center Button Overlay ===
    // We place it in the top-right corner with some padding
    float padding = 10.0f;
    float btn_w = 100.0f;
    float btn_h = 30.0f;

    ImGui::SetCursorPos(ImVec2(map_width - btn_w - padding, padding));

    // Optional: Make it slightly transparent so it doesn't block the map view too much
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.8f);
    if (ImGui::Button("Center View", ImVec2(btn_w, btn_h))) {
        centerMapOnPlayer(map_width, map_height);
    }
    ImGui::PopStyleVar();

    ImGui::End();
}

void MainFrame::drawChatPanel(float chat_width, float chat_height, float chat_pos_x) {
    ImGui::SetNextWindowPos(ImVec2(chat_pos_x, 0));
    ImGui::SetNextWindowSize(ImVec2(chat_width, chat_height * 3.0f / 5.0f)); // 3/5 height
    ImGui::Begin("Chat", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

    // Chat history
    ImGui::BeginChild("ChatHistory", ImVec2(0, -ImGui::GetFrameHeightWithSpacing()), true);
    for (size_t i = 0; i < m_messages.size(); ++i) {
        const auto &msg = m_messages[i];

        if (msg.senderId == client_->getPlayerId()) {
            ImGui::PushTextWrapPos();
            ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "You: %s", msg.text.c_str());
            ImGui::PopTextWrapPos();
        } else if (msg.senderId == -1) {
            // ErrorMsg
            if (m_lastErrorIndex.has_value() && i == m_lastErrorIndex.value()) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
                ImGui::TextWrapped("%s: %s", msg.senderName.c_str(), msg.text.c_str());
                ImGui::PopStyleColor();
            }
        } else if (msg.senderId == -2) {
            // HelpMsg
            if (m_lastHelpIndex.has_value() && i == m_lastHelpIndex.value()) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 0.4f, 1.0f, 1.0f));
                ImGui::TextWrapped("%s: %s", msg.senderName.c_str(), msg.text.c_str());
                ImGui::PopStyleColor();
            }
        } else if (msg.senderId == -3) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 0.4f, 1.0f, 1.0f));
            ImGui::TextWrapped("%s: %s", msg.senderName.c_str(), msg.text.c_str());
            ImGui::PopStyleColor();
        } else {
            ImGui::TextWrapped("%s: %s", msg.senderName.c_str(), msg.text.c_str());
        }
    }
    if (m_gameState.isRevealRound) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 0.4f, 1.0f, 1.0f));
        ImGui::TextWrapped("%s: %s", "[System]", "Mr. X is revealed for the duration of this round");
        ImGui::PopStyleColor();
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
    ImGui::PopItemWidth();

    ImGui::End();
}


void MainFrame::drawTicketCounterandLog(float counter_width, float counter_height, float counter_pos_x) {


    float row_height = 65.0f;
    float button_width = 25.0f;

    // Compute vertical alignment
    float playerTicketsTopY = counter_height * 3.0f / 5.0f;
    float windowPaddingY = ImGui::GetStyle().WindowPadding.y;
    float separatorHeight = ImGui::GetTextLineHeightWithSpacing(); // includes spacing

    float buttonPosY = playerTicketsTopY + separatorHeight - windowPaddingY + 1;

    ImGui::SetNextWindowPos(ImVec2(counter_pos_x - 30.0f, buttonPosY));
    ImGui::SetNextWindowSize(ImVec2(button_width, row_height));


    // Styling: Transparent window background so only the button is visible
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0)); // No padding inside the window

    ImGui::Begin("TrackerButton", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                         ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBackground);

    // The Button fills the entire small window
    const char *sign = m_showMrXLog ? "<" : ">";
    if (ImGui::Button(sign, ImVec2(button_width, row_height))) {
        m_showMrXLog = !m_showMrXLog; // Toggle the table window
    }

    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();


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


    const auto &history = m_gameState.travelLog.entries();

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

                        if (player.role == PlayerRole::MisterX) {
                            if (inventory.tickets.at(TicketType::Halbtax) == 1 && first_double_used) {
                                double_rounds.insert({(int) history.size() + 1, (int) history.size() + 2});
                                first_double_used = 0;
                            } else if (inventory.tickets.at(TicketType::Halbtax) == 0 && second_double_used) {
                                double_rounds.insert({(int) history.size() + 1, (int) history.size() + 2});
                                second_double_used = 0;
                            }
                        }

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

    float current_x = start_x;

    // ------------------------------------------------------------
    // 5. Create a transparent, input-enabled overlay window
    // ------------------------------------------------------------
    ImGui::SetNextWindowPos(ImVec2(start_x, start_y));
    ImGui::SetNextWindowSize(ImVec2(total_width, total_height));
    ImGui::SetNextWindowBgAlpha(0.0f); // fully transparent

    ImGui::Begin("TicketOverlay", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse);

    ImDrawList *draw_list = ImGui::GetForegroundDrawList();

    // ------------------------------------------------------------
    // DRAW A SINGLE SLOT (logic unchanged)
    // ------------------------------------------------------------
    auto drawSlot = [&](const std::string &label, TicketType type) {
        ImVec2 iconMin(current_x, start_y);
        ImVec2 iconMax(current_x + icon_size, start_y + icon_size);

        // 1. Create an invisible button INSIDE a valid window
        ImGui::SetCursorScreenPos(iconMin);
        ImGui::InvisibleButton(("ticket_btn_" + label).c_str(), ImVec2(icon_size, icon_size));

        bool hovered = ImGui::IsItemHovered();
        bool clicked = ImGui::IsItemClicked();

        // 2. Determine icon transparency (unchanged)
        int alpha = 255;
        if ((doublemove_ > 0 && type == TicketType::Halbtax) ||
            (m_selectedTicket && m_selectedTicket.value() != type) || inventory.tickets.at(type) == 0) {
            alpha = 100;
        }

        ImU32 pictureColor = IM_COL32(255, 255, 255, alpha);

        // 3. Draw the icon (foreground layer as before)
        GLuint texID = m_ticket_textures[label];
        if (texID) {
            draw_list->AddImageRounded((void *) (intptr_t) texID, iconMin, iconMax, ImVec2(0, 0), ImVec2(1, 1),
                                       pictureColor, 10.0f);
        }

        // 4. Handle clicks (logic unchanged)
        if (clicked && m_localPlayerId == m_gameState.currentPlayerId) {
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

        // 5. Draw the ticket count (unchanged)
        int count = inventory.tickets.at(type);
        std::string countText = std::to_string(count);

        if (numberfont) {
            ImGui::PushFont(numberfont);
            ImVec2 textSize = ImGui::CalcTextSize(countText.c_str());
            ImGui::PopFont();

            float text_x = current_x + (icon_size - textSize.x) * 0.5f;
            float text_y = start_y + icon_size;

            ImVec2 textPos(text_x, text_y);
            ImU32 outlineCol = IM_COL32(255, 255, 255, 255); // white outline
            ImU32 textCol = IM_COL32(0, 0, 0, 255); // black text
            const ImVec2 offsets[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}};


            // Draw outline
            for (const ImVec2 &off: offsets) {
                draw_list->AddText(numberfont, 0.0f, ImVec2(textPos.x + off.x, textPos.y + off.y), outlineCol,
                                   countText.c_str());
            }

            // Draw main text on top
            draw_list->AddText(numberfont, 0.0f, textPos, textCol, countText.c_str());


            // draw_list->AddText(numberfont, 0.0f, ImVec2(text_x, text_y), IM_COL32(0, 0, 0, 255), countText.c_str());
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

    ImGui::End();
}


void MainFrame::drawMrXTable(bool *p_open) {
    if (!*p_open)
        return;

    // Window position & size
    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(300, 440), ImGuiCond_Always);

    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.1f, 0.1f, 0.1f, 0.95f));

    std::vector<ImU32> color_bg = {IM_COL32(50, 50, 50, 150), IM_COL32(200, 50, 50, 200)};

    if (ImGui::Begin("Travel Log Mister X", p_open,
                     ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize)) {
        ImGui::Separator();
        ImGui::Text("Round - Tickettype - Location");

        const std::unordered_set<int> reveal_rounds = {3, 8, 13, 18, 24};

        if (ImGui::BeginTable("LogTable", 6,
                              ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersOuter)) {
            ImGui::TableSetupColumn("Round", ImGuiTableColumnFlags_WidthFixed, 20.0f);
            ImGui::TableSetupColumn("Ticket", ImGuiTableColumnFlags_WidthFixed, 70.0f);
            ImGui::TableSetupColumn("Location", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Round", ImGuiTableColumnFlags_WidthFixed, 20.0f);
            ImGui::TableSetupColumn("Ticket", ImGuiTableColumnFlags_WidthFixed, 70.0f);
            ImGui::TableSetupColumn("Location", ImGuiTableColumnFlags_WidthStretch);
            // ImGui::TableHeadersRow();

            const auto &history = m_gameState.travelLog.entries();

            for (int row = 0; row < 12; ++row) {
                ImGui::TableNextRow(0, 30);

                // --- LEFT CELL ---
                int left_turn = row + 1;
                bool left_has_move = left_turn - 1 < history.size();
                auto left_ticket = left_has_move ? history[left_turn - 1].ticket : (TicketType) -1;
                bool left_isReveal = reveal_rounds.count(left_turn);

                // Number column
                ImGui::TableSetColumnIndex(0);
                if (left_isReveal) {
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, color_bg[1]);
                }
                ImGui::TextDisabled("%02d", left_turn);

                // Ticket column
                ImGui::TableSetColumnIndex(1);
                if (left_isReveal) {
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, color_bg[1]);
                }

                if (left_has_move) {
                    if (left_isReveal) {
                        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, color_bg[1]);
                    } else {
                        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, color_bg[0]);
                    }

                    std::string label = ticketTypeToString(left_ticket);
                    if (m_ticket_textures.count(label)) {
                        ImGui::Image((void *) (intptr_t) m_ticket_textures[label], ImVec2(25, 25));

                        if (double_rounds.count(left_turn)) {
                            ImGui::SameLine();
                            std::string halbtax_label = ticketTypeToString(TicketType::Halbtax);
                            if (m_ticket_textures.count(halbtax_label)) {
                                ImGui::Image((void *) (intptr_t) m_ticket_textures[halbtax_label], ImVec2(25, 25));
                            } else {
                                ImGui::Text("%s", halbtax_label.c_str());
                            }
                        }
                    } else {
                        ImGui::Text("%s", label.c_str());
                    }
                }

                // Location column
                ImGui::TableSetColumnIndex(2);
                if (left_isReveal) {
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, color_bg[1]);
                }

                if (left_has_move) {
                    if (left_isReveal) {
                        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, color_bg[1]);
                        for (auto it: reveal_rounds) {
                            if (it <= history.size() && it == left_turn) {
                                ImGui::PushFont(numberfont);
                                ImGui::Text("%d", history.at(it - 1).destination);
                                ImGui::PopFont();
                            }
                        }
                    } else {
                        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, color_bg[0]);
                        ImGui::Text("-");
                    }
                }

                // --- RIGHT CELL ---
                int right_turn = row + 13;
                bool right_has_move = right_turn - 1 < history.size();
                auto right_ticket = right_has_move ? history[right_turn - 1].ticket : (TicketType) -1;
                bool right_isReveal = reveal_rounds.count(right_turn);

                // Number column
                ImGui::TableSetColumnIndex(3);
                if (right_isReveal) {
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, color_bg[1]);
                }
                ImGui::TextDisabled("%02d", right_turn);

                // Ticket column
                ImGui::TableSetColumnIndex(4);
                if (right_isReveal) {
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, color_bg[1]);
                }
                if (right_has_move) {
                    if (right_isReveal) {
                        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, color_bg[1]);
                    } else {
                        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, color_bg[0]);
                    }


                    std::string label = ticketTypeToString(right_ticket);
                    if (m_ticket_textures.count(label)) {
                        ImGui::Image((void *) (intptr_t) m_ticket_textures[label], ImVec2(25, 25));

                        if (double_rounds.count(right_turn)) {
                            ImGui::SameLine();
                            std::string halbtax_label = ticketTypeToString(TicketType::Halbtax);
                            if (m_ticket_textures.count(halbtax_label)) {
                                ImGui::Image((void *) (intptr_t) m_ticket_textures[halbtax_label], ImVec2(25, 25));
                            } else {
                                ImGui::Text("%s", halbtax_label.c_str());
                            }
                        }
                    } else {
                        ImGui::Text("%s", label.c_str());
                    }
                }

                // Location column
                ImGui::TableSetColumnIndex(5);
                if (right_isReveal) {
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, color_bg[1]);
                }

                if (right_has_move) {
                    if (right_isReveal) {
                        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, color_bg[1]);
                        for (auto it: reveal_rounds) {
                            if (it <= history.size() && it == right_turn) {
                                ImGui::PushFont(numberfont);
                                ImGui::Text("%d", history.at(it - 1).destination);
                                ImGui::PopFont();
                            }
                        }
                    } else {
                        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, color_bg[0]);
                        ImGui::Text("-");
                    }
                }
            }

            ImGui::EndTable();
        }
    }

    ImGui::End();
    ImGui::PopStyleColor();
}
