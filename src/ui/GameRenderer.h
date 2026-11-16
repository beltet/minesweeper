#pragma once

#include <QPainter>
#include <QSize>
#include <QPoint>
#include <QColor>
#include <QFont>
#include <QRect>
#include <vector>
#include "GameEngine.h"
#include "Theme.h"

/**
 * Overlay state for the renderer — tracks transient UI state such as
 * mouse presses, keyboard focus and chord-preview cells.
 */
struct OverlayState {
    bool facePressed = false;              // smiley nedtryckt
    bool smileyPressed = false;            // särskilt smiley-tryck (ej chord-gest)
    bool gestureActive = false;            // giltig öppnings-/chord-gest hålls nere
    int pressedCol = -1, pressedRow = -1;  // ruta nedtryckt med vänster knapp (-1 = ingen)
    std::vector<Pos> chordPreview;         // rutor som förhandsvisas vid chord
    int focusCol = -1, focusRow = -1;      // tangentbordsfokus (-1 = ingen)
    int openMenu = -1;                     // -1=ingen, 0=Game, 1=Help
};

/**
 * Central rendering function — the single source of truth for all game visuals.
 * Renders menu bar, top panel (mines, smiley, timer) and the board.
 *
 * Automatically disables Antialiasing, TextAntialiasing and SmoothPixmapTransform
 * so that screenshots and the live window always look identical.
 */
void renderGame(QPainter& p, const GameEngine& engine, QSize size,
                const OverlayState& ov = OverlayState{});
