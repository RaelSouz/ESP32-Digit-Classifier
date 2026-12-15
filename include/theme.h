#pragma once
#include <cstdint>

namespace ui_theme {
    // Colors
    constexpr uint32_t BG = 0xF5F5F5;
    constexpr uint32_t SURFACE = 0xFFFFFF;
    constexpr uint32_t BORDER = 0xE0E0E0;
    constexpr uint32_t BORDER_CANVAS = 0xBDBDBD;
    constexpr uint32_t ACCENT = 0x2196F3;
    constexpr uint32_t ON_ACCENT = 0xFFFFFF;
    constexpr uint32_t TEXT = 0x212121;
    constexpr uint32_t TEXT_MUTED = 0x616161;
    constexpr uint32_t TEXT_EMPTY = 0x9E9E9E;
    constexpr uint32_t TEXT_HINT = 0x6B6B6B;
    constexpr uint32_t TRACK = 0xE8E8E8;
    constexpr uint32_t BAR[3] = {0x2196F3, 0x64B5F6, 0x90CAF9};
    constexpr uint32_t TOP3_TEXT[3] = {0x0D6EBD, 0x212121, 0x616161};

    // Brush positions, sizes, and radius
    constexpr int CANVAS_X = 10;
    constexpr int CANVAS_Y = 10;
    constexpr int CLEAN_X = 10;
    constexpr int CLEAN_Y = 190;
    constexpr int CLEAN_W = 48;
    constexpr int CLEAN_H = 40;
    constexpr int CLEAN_R = 12;
    constexpr int CLASSIFY_X = 66;
    constexpr int CLASSIFY_Y = 190;
    constexpr int CLASSIFY_W = 112;
    constexpr int CLASSIFY_H = 40;
    constexpr int CLASSIFY_R = 12;
    constexpr int PANEL_X = 188;
    constexpr int PANEL_Y = 10;
    constexpr int PANEL_W = 122;
    constexpr int PANEL_H = 220;
    constexpr int TOP3_Y0 = 98;
    constexpr int TOP3_STEP = 22;
    constexpr int TOP3_BAR_X = 18;
    constexpr int TOP3_BAR_W = 44;
    constexpr int TOP3_BAR_H = 10;
    constexpr int TOP3_BAR_R = 5;
    constexpr int TOP3_DIGIT_W = 14;
    constexpr int TOP3_PCT_X = 66;
    constexpr int TOP3_PCT_W = 38;
    constexpr int BRUSH_RADIUS = 4;
    constexpr int BRUSH_GRAY = 100;
}