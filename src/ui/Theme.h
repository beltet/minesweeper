#pragma once

#include <QColor>

// Theme — enda källan till alla mått och färger.
// Enligt docs/UI_SPEC.md, alla värden i logiska pixlar vid 1x.

namespace Theme {

// === Layoutmått ===

constexpr int TILE_SIZE = 16;
constexpr int TILE_STICKY = 2;   // stängd ruta: upphöjd kant

// Toppanel
constexpr int TOPBAR_X = 7;
constexpr int TOPBAR_Y = 26;
constexpr int TOPBAR_W = 150;    // kommer sättas dynamiskt i BoardWidget
constexpr int TOPBAR_H = 34;
constexpr int TOPBAR_INNER_X = 9;
constexpr int TOPBAR_INNER_Y = 28;
constexpr int TOPBAR_INNER_W = 146;
constexpr int TOPBAR_INNER_H = 30;

// Displays
constexpr int DISPLAY_W = 39;
constexpr int DISPLAY_H = 23;
constexpr int DISPLAY_X_MINES = 13;
constexpr int DISPLAY_X_TIMER = 112;
constexpr int DISPLAY_Y = 31;

// Smiley
constexpr int SMILEY_SIZE = 26;
constexpr int SMILEY_X = 69;
constexpr int SMILEY_Y = 30;
constexpr int FACE_SIZE = 19;
constexpr int FACE_OFFSET = 3;  // ansiktet börjar (3,3) i knappen

// Spelfält
constexpr int BOARD_FRAME_X = 7;
constexpr int BOARD_FRAME_Y = 66;
constexpr int BOARD_FRAME_THICKNESS = 3;
constexpr int BOARD_INNER_X = 10;
constexpr int BOARD_INNER_Y = 69;

// Marginaler
constexpr int MARGIN_TOP = 7;     // under menyraden
constexpr int MARGIN_BOTTOM = 7;
constexpr int MARGIN_LEFT = 7;
constexpr int MARGIN_RIGHT = 7;

// Menyrad
constexpr int MENUBAR_H = 19;

// === Färger ===

inline constexpr QColor COLOR_BACKGROUND   = QColor(0xC0, 0xC0, 0xC0);
inline constexpr QColor COLOR_LIGHT        = QColor(0xFF, 0xFF, 0xFF);
inline constexpr QColor COLOR_DARK         = QColor(0x80, 0x80, 0x80);
inline constexpr QColor COLOR_BLACK        = QColor(0x00, 0x00, 0x00);
inline constexpr QColor COLOR_DISPLAY_BG   = QColor(0x00, 0x00, 0x00);
inline constexpr QColor COLOR_SEGMENT_ON   = QColor(0xFF, 0x00, 0x00);
inline constexpr QColor COLOR_SEGMENT_OFF  = QColor(0x40, 0x00, 0x00);
inline constexpr QColor COLOR_RED          = QColor(0xFF, 0x00, 0x00);
inline constexpr QColor COLOR_YELLOW       = QColor(0xFF, 0xFF, 0x00);
inline constexpr QColor COLOR_WHITE        = QColor(0xFF, 0xFF, 0xFF);

// Sifferfärger: index = siffran (1..8)
inline constexpr QColor DIGIT_COLORS[] = {
    {},                        // 0 ej använd
    QColor(0x00, 0x00, 0xFF),  // 1 - blå
    QColor(0x00, 0x80, 0x00),  // 2 - grön
    QColor(0xFF, 0x00, 0x00),  // 3 - röd
    QColor(0x00, 0x00, 0x80),  // 4 - mörkblå
    QColor(0x80, 0x00, 0x00),  // 5 - mörkröd
    QColor(0x00, 0x80, 0x80),  // 6 - mörkcyan
    QColor(0x00, 0x00, 0x00),  // 7 - svart
    QColor(0x80, 0x80, 0x80),  // 8 - grå
};

// === Bevel-ringfärger (över+vänster / neder+höger) ===

struct BevelColors {
    QColor light;
    QColor dark;
};

// Raised 2 px (knapp)
inline BevelColors RAISED_2 = { COLOR_LIGHT, QColor(0x00,0x00,0x00) };
// Raised 2 px ring 1
inline BevelColors RAISED_2_1 = { COLOR_BACKGROUND, COLOR_DARK };

// Sunken 2 px (panel)
inline BevelColors SUNKEN_2 = { COLOR_DARK, COLOR_LIGHT };
// Sunken 2 px ring 1
inline BevelColors SUNKEN_2_1 = { COLOR_BLACK, COLOR_BACKGROUND };

// Spelfältsram 3 px
inline BevelColors BOARD_3_0 = { COLOR_DARK, COLOR_LIGHT };
inline BevelColors BOARD_3_1 = { COLOR_BLACK, COLOR_BACKGROUND };
inline BevelColors BOARD_3_2 = { COLOR_DARK, COLOR_BACKGROUND };

}  // namespace Theme
