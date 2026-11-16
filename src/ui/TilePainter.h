#pragma once

#include <QRect>
#include <QPainter>
#include <QColor>

class GameEngine;  // fwd

class TilePainter {
public:
    // Stängd ruta: raised 2 px bevel.
    static void drawClosedTile(QPainter& p, int x, int y);

    // Öppen ruta: plan yta med grå över-/vänsterkant.
    static void drawOpenTile(QPainter& p, int x, int y);

    // Nedtryckt förhandsvisning: samma som öppen tom ruta.
    static void drawPressedTile(QPainter& p, int x, int y);

    // Flagga på stängd ruta.
    static void drawFlag(QPainter& p, int x, int y);

    // Frågetecken (5x7) på stängd ruta.
    static void drawQuestion(QPainter& p, int x, int y);

    // Mina på öppen ruta. exploded=true = röd bakgrund.
    static void drawMine(QPainter& p, int x, int y, bool exploded);

    // Felkryss (rött X) på stängd ruta med fel flagga.
    static void drawWrongFlag(QPainter& p, int x, int y);

    // Siffra 1-8 med 5x7-bitmaps i klassisk färg.
    static void drawDigit(QPainter& p, int x, int y, unsigned char digit);
};
