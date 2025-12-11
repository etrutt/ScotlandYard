#ifndef STYLE_H_
#define STYLE_H_

#include "imgui.h"

extern ImFont *regularfont;
extern ImFont *numberfont;

inline void setModernImGuiStyle() {
    ImGuiStyle &style = ImGui::GetStyle();

    // 1. COLORS: Define a clean color palette
    // This is a common dark/flat theme
    ImVec4 *colors = style.Colors;

    // Backgrounds
    colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.12f, 0.12f, 1.00f); // Main background (near black)
    colors[ImGuiCol_PopupBg] = ImVec4(0.10f, 0.10f, 0.10f, 0.94f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.12f, 0.12f, 0.12f, 1.00f); // Window Title Bar (matches BG for clean look)
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.15f, 0.15f, 0.15f, 1.00f); // Active Title Bar (slightly darker)
    colors[ImGuiCol_FrameBg] = ImVec4(0.20f, 0.20f, 0.20f, 1.00f); // Input/Widget Background
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);

    // Primary Interactive Color (e.g., a nice blue/cyan)
    ImVec4 accent_color = ImVec4(0.00f, 0.50f, 0.80f, 1.00f);
    colors[ImGuiCol_CheckMark] = accent_color;
    colors[ImGuiCol_SliderGrab] = accent_color;
    colors[ImGuiCol_SliderGrabActive] = accent_color;

    // Buttons/Headers
    colors[ImGuiCol_Header] = ImVec4(0.20f, 0.20f, 0.20f, 0.70f); // Table/Tree Headers
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.25f, 0.25f, 0.25f, 0.80f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.15f, 0.15f, 0.15f, 1.00f); // Button background
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);

    // Separators/Borders
    colors[ImGuiCol_Separator] = ImVec4(0.20f, 0.20f, 0.20f, 0.60f);
    colors[ImGuiCol_Border] = ImVec4(0.18f, 0.18f, 0.18f, 1.00f);

    // 2. SHAPES: Make it cleaner and rounder
    style.WindowRounding = 6.0f; // Slight rounding for the main window
    style.FrameRounding = 3.0f; // Slight rounding for buttons/inputs
    style.ScrollbarRounding = 9.0f; // Fully rounded scrollbars
    style.GrabRounding = 3.0f; // Rounding for slider/scrollbar grabs
    style.ChildRounding = 3.0f;

    // 3. SPACING: Adjust for a more spacious feel
    style.ItemSpacing = ImVec2(8, 6);
    style.WindowPadding = ImVec2(8, 8);
    style.FramePadding = ImVec2(6, 4);

    // 4. BORDER: Minimal border for a flatter look
    style.FrameBorderSize = 0.0f;
    style.WindowBorderSize = 0.0f;
    style.PopupBorderSize = 1.0f;

    // 5. FONT: Load a custom font (optional)
    ImGuiIO &io = ImGui::GetIO();

    // Load a custom font (change the path to your font file)
    regularfont = io.Fonts->AddFontFromFileTTF("../assets/fonts/arial.ttf", 16.0f);
    numberfont = io.Fonts->AddFontFromFileTTF("../assets/fonts/font_number.ttf", 16.0f);
    // Optionally, you can load multiple fonts or select a default font
    // Example: Use a default font if custom font fails to load
    if (io.Fonts->Fonts.empty()) {
        io.Fonts->AddFontDefault();
    }
}

#endif // STYLE_H_
