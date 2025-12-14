#include "game_end_frame.hpp"

#include <SDL.h>
#include <SDL_image.h>
#include <SDL_opengl.h>

#include <algorithm>
#include <limits>

#include "map_data.hpp"

namespace {
    std::string ticketLabel(TicketType type) {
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

namespace {
    std::string swissToOriginal(const std::string &swiss) {
        if (swiss == "Bus") {
            return "Taxi";
        } else if (swiss == "SBahn") {
            return "Bus";
        } else if (swiss == "IC") {
            return "Underground";
        } else if (swiss == "GA") {
            return "Black";
        } else if (swiss == "HalbTax") {
            return "Double";
        } else {
            return "Taxi";
        }
    }
} // namespace

GameEndFrame::GameEndFrame(const GameEndMessage &message, const GameState &finalState, const std::string &mapImagePath,
                           const GameEdition &edition, Client *client) :
    winner_(message.winner), reason_(message.reason), history_(message.history), finalState_(finalState),
    edition_(edition), client_(client) {
    if (edition == GameEdition::SWISS) {
        nodes_ = GetSwitzerlandMapNodes();
    } else {
        nodes_ = GetOriginalMapNodes();
    }

    for (const auto &node: nodes_) {
        nodeById_[node.index] = node;
    }

    // order entries by round
    orderedEntries_ = history_.entries();
    std::sort(orderedEntries_.begin(), orderedEntries_.end(),
              [](const auto &lhs, const auto &rhs) { return lhs.round < rhs.round; });
    currentStep_ = orderedEntries_.empty() ? 0 : 1;


    GameEdition gameEdition = client->getTempEdition();
    if (gameEdition == GameEdition::SWISS) {
        ticketTextures_["Bus"] = loadTextureFromFile("../assets/swiss/PostAuto.png");
        ticketTextures_["SBahn"] = loadTextureFromFile("../assets/swiss/SBahn.png");
        ticketTextures_["IC"] = loadTextureFromFile("../assets/swiss/IC.png");
        ticketTextures_["GA"] = loadTextureFromFile("../assets/swiss/BlackSBB.png");
        ticketTextures_["HalbTax"] = loadTextureFromFile("../assets/swiss/HalbTax_purple.png");
    } else {
        ticketTextures_["Bus"] = loadTextureFromFile("../assets/london/TAXI.png");
        ticketTextures_["SBahn"] = loadTextureFromFile("../assets/london/BUS.png");
        ticketTextures_["IC"] = loadTextureFromFile("../assets/london/UNDERGROUND.png");
        ticketTextures_["GA"] = loadTextureFromFile("../assets/london/BLACK.png");
        ticketTextures_["HalbTax"] = loadTextureFromFile("../assets/london/DOUBLE.png");
    }

    if (!loadMapTexture(mapImagePath)) {
        SDL_Log("Failed to load map texture for GameEndFrame: %s", mapImagePath.c_str());
    }
}

GameEndFrame::~GameEndFrame() {
    if (mapTexture_ != 0) {
        glDeleteTextures(1, &mapTexture_);
    }
    for (auto &[_, tex]: ticketTextures_) {
        if (tex != 0) {
            glDeleteTextures(1, &tex);
        }
    }
}

GLuint GameEndFrame::loadTextureFromFile(const std::string &path) {
    SDL_Surface *surface = IMG_Load(path.c_str());
    if (!surface) {
        SDL_Log("Failed to load image: %s. Error: %s", path.c_str(), IMG_GetError());
        return 0;
    }

    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    GLint format = surface->format->BytesPerPixel == 4 ? GL_RGBA : GL_RGB;
    glTexImage2D(GL_TEXTURE_2D, 0, format, surface->w, surface->h, 0, format, GL_UNSIGNED_BYTE, surface->pixels);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);
    SDL_FreeSurface(surface);
    return textureID;
}

bool GameEndFrame::loadMapTexture(const std::string &path) {
    SDL_Surface *surface = IMG_Load(path.c_str());
    if (!surface) {
        SDL_Log("Failed to load image: %s", IMG_GetError());
        return false;
    }

    mapW_ = surface->w;
    mapH_ = surface->h;

    glGenTextures(1, &mapTexture_);
    glBindTexture(GL_TEXTURE_2D, mapTexture_);

    GLint format = surface->format->BytesPerPixel == 4 ? GL_RGBA : GL_RGB;
    glTexImage2D(GL_TEXTURE_2D, 0, format, mapW_, mapH_, 0, format, GL_UNSIGNED_BYTE, surface->pixels);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);
    SDL_FreeSurface(surface);
    return true;
}

ImVec2 GameEndFrame::nodeToScreen(int nodeId, float scale, const ImVec2 &origin) const {
    auto it = nodeById_.find(nodeId);
    if (it == nodeById_.end()) {
        return ImVec2(-std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity());
    }
    return ImVec2(origin.x + it->second.pos.x * scale, origin.y + it->second.pos.y * scale);
}

void GameEndFrame::drawRouteOverlay(ImDrawList *draw_list, float scale, const ImVec2 &origin) {
    if (orderedEntries_.empty()) {
        return;
    }

    const int shown = std::clamp(currentStep_, 1, static_cast<int>(orderedEntries_.size()));

    ImU32 lineColor = IM_COL32(255, 80, 80, 240);
    ImU32 fadedLineColor = IM_COL32(255, 80, 80, 150);
    ImU32 markerColor = IM_COL32(0, 0, 0, 255);
    float markerRadius = 20.0f * scale;
    float lineThickness = 12.0f * scale;

    ImVec2 prev = nodeToScreen(orderedEntries_.front().destination, scale, origin);

    for (int i = 0; i < shown; ++i) {
        const auto &entry = orderedEntries_[i];
        ImVec2 pos = nodeToScreen(entry.destination, scale, origin);

        if (i > 0) {
            ImU32 color = (i == shown - 1) ? lineColor : fadedLineColor;
            draw_list->AddLine(prev, pos, color, lineThickness);
        }

        ImU32 fill = (i == shown - 1) ? IM_COL32(255, 255, 255, 255) : IM_COL32(255, 255, 255, 200);
        draw_list->AddCircleFilled(pos, markerRadius, fill);
        draw_list->AddCircle(pos, markerRadius, markerColor, 0, 2.5f);

        std::string label = std::to_string(entry.round);
        float labelFontSize = 20.0f * scale;
        ImVec2 textSize;
        if (numberfont) {
            textSize = numberfont->CalcTextSizeA(labelFontSize, FLT_MAX, 0.0f, label.c_str());
        } else {
            textSize = ImGui::CalcTextSize(label.c_str());
        }
        float bgRadius = std::max(markerRadius * 0.7f, std::max(textSize.x, textSize.y) * 0.7f);
        ImU32 labelBg = IM_COL32(255, 200, 80, 240);
        draw_list->AddCircleFilled(pos, bgRadius, labelBg);
        if (numberfont) {
            draw_list->AddText(numberfont, labelFontSize, ImVec2(pos.x - textSize.x * 0.5f, pos.y - textSize.y * 0.5f),
                               IM_COL32(0, 0, 0, 255), label.c_str());
        } else {
            draw_list->AddText(ImVec2(pos.x - textSize.x * 0.5f, pos.y - textSize.y * 0.5f), IM_COL32(0, 0, 0, 255),
                               label.c_str());
        }

        prev = pos;
    }
}

void GameEndFrame::handleMapControls(float viewWidth, float viewHeight, float baseScale, const ImVec2 &canvasOrigin) {
    ImGuiIO &io = ImGui::GetIO();
    float scale = baseScale * zoom_;

    // Recenter if the view size changed (e.g., window resize)
    if (viewWidth != lastViewW_ || viewHeight != lastViewH_) {
        origin_.x = (viewWidth - static_cast<float>(mapW_) * scale) / 2.0f;
        origin_.y = (viewHeight - static_cast<float>(mapH_) * scale) / 2.0f;
        lastViewW_ = viewWidth;
        lastViewH_ = viewHeight;
    }

    ImVec2 localMouse(io.MousePos.x - canvasOrigin.x, io.MousePos.y - canvasOrigin.y);

    if (ImGui::IsWindowHovered()) {
        // Zoom around mouse position
        if (io.MouseWheel != 0.0f) {
            ImVec2 mapBefore((localMouse.x - origin_.x) / scale, (localMouse.y - origin_.y) / scale);

            if (io.MouseWheel > 0)
                zoom_ += zoomSpeed_;
            else if (io.MouseWheel < 0)
                zoom_ -= zoomSpeed_;

            if (zoom_ < 1.0f)
                zoom_ = 1.0f;
            if (zoom_ > 4.0f)
                zoom_ = 4.0f;

            scale = baseScale * zoom_;
            origin_.x = localMouse.x - mapBefore.x * scale;
            origin_.y = localMouse.y - mapBefore.y * scale;
        }

        // Panning
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            isPanning_ = true;
            panStartMouse_ = localMouse;
            panStartOrigin_ = origin_;
        }
        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
            isPanning_ = false;
        }
        if (isPanning_ && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            ImVec2 delta(localMouse.x - panStartMouse_.x, localMouse.y - panStartMouse_.y);
            origin_.x = panStartOrigin_.x + delta.x;
            origin_.y = panStartOrigin_.y + delta.y;
        }
    }

    // Clamp origin to keep map within view bounds
    float mapPixelW = static_cast<float>(mapW_) * scale;
    float mapPixelH = static_cast<float>(mapH_) * scale;
    origin_.x = std::min(0.0f, std::max(origin_.x, viewWidth - mapPixelW));
    origin_.y = std::min(0.0f, std::max(origin_.y, viewHeight - mapPixelH));
}

void GameEndFrame::Draw(int window_width, int window_height) {
    const float padding = 12.0f;
    ImVec2 viewportPos = ImGui::GetMainViewport()->Pos;
    ImVec2 windowPos(viewportPos.x + padding, viewportPos.y + padding);
    ImVec2 windowSize(window_width - 2 * padding, window_height - 2 * padding);

    ImGui::SetNextWindowPos(windowPos);
    ImGui::SetNextWindowSize(windowSize);

    ImGui::Begin("Game Over", nullptr,
                 ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

    ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "Winner: %s", winner_.c_str());
    ImGui::TextWrapped("%s", reason_.c_str());

    ImGui::Separator();

    // controls
    if (ImGui::Button("Back")) {
        currentStep_ = std::max(1, currentStep_ - 1);
    }
    ImGui::SameLine();
    if (ImGui::Button("Next")) {
        currentStep_ = std::min(static_cast<int>(orderedEntries_.size()), currentStep_ + 1);
    }
    ImGui::SameLine();
    ImGui::Text("Round %d / %zu", currentStep_, orderedEntries_.size());

    ImGui::Separator();

    float contentHeight = windowSize.y - 180.0f;
    float mapWidth = windowSize.x * 0.58f;
    float tableWidth = windowSize.x - mapWidth - padding;

    // Map panel
    ImGui::BeginChild("MapPanel", ImVec2(mapWidth, contentHeight), true);
    if (mapTexture_ != 0) {
        ImVec2 canvasMin = ImGui::GetCursorScreenPos();
        float baseScale = std::min(mapWidth / static_cast<float>(mapW_), contentHeight / static_cast<float>(mapH_));
        handleMapControls(mapWidth, contentHeight, baseScale, canvasMin);

        float scale = baseScale * zoom_;
        ImVec2 mapSize(mapW_ * scale, mapH_ * scale);
        ImVec2 origin(canvasMin.x + origin_.x, canvasMin.y + origin_.y);

        ImDrawList *draw_list = ImGui::GetWindowDrawList();
        draw_list->AddImage((void *) (intptr_t) mapTexture_, origin,
                            ImVec2(origin.x + mapSize.x, origin.y + mapSize.y));

        drawRouteOverlay(draw_list, scale, origin);
    } else {
        ImGui::Text("Map texture missing.");
    }
    ImGui::EndChild();

    ImGui::SameLine();

    // Travel log table
    ImGui::BeginChild("TravelLog", ImVec2(tableWidth, contentHeight), true);
    if (ImGui::BeginTable("LogTable", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY)) {
        ImGui::TableSetupColumn("Round", ImGuiTableColumnFlags_WidthFixed, 60.0f);
        ImGui::TableSetupColumn("Destination", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Ticket", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableHeadersRow();

        for (int i = 0; i < static_cast<int>(orderedEntries_.size()); ++i) {
            const auto &entry = orderedEntries_[i];
            bool highlighted = (i == currentStep_ - 1);
            if (highlighted) {
                ImGui::TableNextRow(ImGuiTableRowFlags_None, ImGui::GetTextLineHeight() * 1.4f);
            } else {
                ImGui::TableNextRow();
            }

            ImGui::TableNextColumn();
            if (highlighted) {
                ImGui::TextColored(ImVec4(1, 0.8f, 0.2f, 1), "%d", entry.round);
            } else {
                ImGui::Text("%d", entry.round);
            }

            ImGui::TableNextColumn();
            auto nodeIt = nodeById_.find(entry.destination);
            std::string name;
            if (edition_ == GameEdition::SWISS) {
                name = nodeIt != nodeById_.end() ? nodeIt->second.name : ("#" + std::to_string(entry.destination));
            } else {
                name = "#" + std::to_string(entry.destination);
            }
            ImGui::TextWrapped("%s", name.c_str());

            ImGui::TableNextColumn();
            std::string ticketLabelStr = ticketLabel(entry.ticket);
            auto texIt = ticketTextures_.find(ticketLabelStr);
            if (texIt != ticketTextures_.end() && texIt->second != 0) {
                ImGui::Image((void *) (intptr_t) texIt->second, ImVec2(20, 20));
                ImGui::SameLine();
            }
            std::string displayLabel;
            if (edition_ == GameEdition::ORIGINAL) {
                displayLabel = swissToOriginal(ticketLabelStr);
            } else {
                displayLabel = ticketLabelStr;
            }
            ImGui::Text("%s", displayLabel.c_str());
        }
        ImGui::EndTable();
    }
    ImGui::EndChild();

    ImGui::Separator();

    if (ImGui::Button("Close")) {
        shouldClose_ = true;
    }

    ImGui::End();
}
