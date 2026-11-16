#include "TilePainter.h"
#include "Theme.h"
#include "Bevel.h"
#include "DigitDisplay.h"
#include "SmileyButton.h"
#include "GameEngine.h"
#include <QPainter>
#include <QSize>

// 5x7 siffermatriser — MSB-först, 5 bitar per rad, bit 4 = vänster pixel (1<<(4-col))
// Index: 0=1, 1=2, ..., 8=? (Frågetecken)
static const unsigned char DIGIT_BITMAPS[9][7] = {
    // 1
    {0b00100,0b01100,0b00100,0b00100,0b00100,0b00100,0b01110},
    // 2
    {0b01110,0b10001,0b00001,0b00010,0b00100,0b01000,0b11111},
    // 3
    {0b11110,0b00001,0b00001,0b01110,0b00001,0b00001,0b11110},
    // 4
    {0b00010,0b00110,0b01010,0b10010,0b11111,0b00010,0b00010},
    // 5
    {0b11111,0b10000,0b10000,0b11110,0b00001,0b10001,0b00010},
    // 6
    {0b01110,0b10000,0b10000,0b11110,0b10001,0b10001,0b01110},
    // 7
    {0b11111,0b00001,0b00010,0b00100,0b01000,0b01000,0b01000},
    // 8
    {0b01110,0b10001,0b10001,0b01110,0b10001,0b10001,0b01110},
    // ? (frågetecken)
    {0b01110,0b10001,0b00001,0b00010,0b00100,0b00000,0b00100},
};

void TilePainter::drawClosedTile(QPainter& p, int x, int y) {
    // Klipp till 16x16 — inget bevel-rand kan läcka utanför.
    p.save();
    p.setClipRect(x, y, 16, 16, Qt::IntersectClip);
    Bevel::drawTileRaised(p, QRect(x, y, 16, 16));
    p.restore();
}

void TilePainter::drawOpenTile(QPainter& p, int x, int y) {
    // 16x16 plan ruta — fyll bakgrund, rita överkant och vänsterkant i grått
    // Klipp så linjerna inte läcker utanför tile.
    p.save();
    p.setClipRect(x, y, 16, 16, Qt::IntersectClip);
    p.fillRect(x + 1, y + 1, 14, 14, Theme::COLOR_BACKGROUND);
    p.setPen(Theme::COLOR_DARK);
    p.drawLine(x, y, x + 15, y);      // överkant
    p.drawLine(x, y, x, y + 15);      // vänsterkant
    p.restore();
}

void TilePainter::drawPressedTile(QPainter& p, int x, int y) {
    // Samma som öppen tom ruta (förhandsvisning)
    // Klipp så linjerna inte läcker utanför tile.
    p.save();
    p.setClipRect(x, y, 16, 16, Qt::IntersectClip);
    p.fillRect(x + 1, y + 1, 14, 14, Theme::COLOR_BACKGROUND);
    p.setPen(Theme::COLOR_DARK);
    p.drawLine(x, y, x + 15, y);
    p.drawLine(x, y, x, y + 15);
    p.restore();
}

void TilePainter::drawFlag(QPainter& p, int x, int y) {
    p.save();
    p.setClipRect(x, y, 16, 16, Qt::IntersectClip);
    // Stång: x=8 (lokal), y=4..11
    p.setPen(Theme::COLOR_BLACK);
    p.drawLine(x + 8, y + 4, x + 8, y + 11);
    // Vimpel (röd):
    // y=4:  x=5..7
    // y=5:  x=3..7
    // y=6:  x=2..7
    // y=7:  x=3..7
    // y=8:  x=5..7
    p.setPen(Theme::COLOR_RED);
    for (int dx = 5; dx <= 7; ++dx) p.fillRect(x + dx, y + 4, 1, 1, Theme::COLOR_RED);
    for (int dx = 3; dx <= 7; ++dx) p.fillRect(x + dx, y + 5, 1, 1, Theme::COLOR_RED);
    for (int dx = 2; dx <= 7; ++dx) p.fillRect(x + dx, y + 6, 1, 1, Theme::COLOR_RED);
    for (int dx = 3; dx <= 7; ++dx) p.fillRect(x + dx, y + 7, 1, 1, Theme::COLOR_RED);
    for (int dx = 5; dx <= 7; ++dx) p.fillRect(x + dx, y + 8, 1, 1, Theme::COLOR_RED);
    // Bas (svart): x=6..10, y=11 och x=5..11, y=12
    p.setPen(Theme::COLOR_BLACK);
    for (int dx = 6; dx <= 10; ++dx) p.fillRect(x + dx, y + 11, 1, 1, Theme::COLOR_BLACK);
    for (int dx = 5; dx <= 11; ++dx) p.fillRect(x + dx, y + 12, 1, 1, Theme::COLOR_BLACK);
    p.restore();
}

void TilePainter::drawQuestion(QPainter& p, int x, int y) {
    p.save();
    p.setClipRect(x, y, 16, 16, Qt::IntersectClip);
    // 5x7 matris på (6,4) lokalt
    p.setPen(Theme::COLOR_BLACK);
    for (int row = 0; row < 7; ++row) {
        unsigned char bits = DIGIT_BITMAPS[8][row];  // ?-matrisen
        for (int col = 0; col < 5; ++col) {
            if (bits & (1 << (4 - col))) {
                p.fillRect(x + 6 + col, y + 4 + row, 1, 1, Theme::COLOR_BLACK);
            }
        }
    }
    p.restore();
}

void TilePainter::drawMine(QPainter& p, int x, int y, bool exploded) {
    p.save();
    p.setClipRect(x, y, 16, 16, Qt::IntersectClip);
    // Kropp: centrum (8,8), radie 4 → (x-8)²+(y-8)²≤16
    QColor col = exploded ? Theme::COLOR_RED : Theme::COLOR_BLACK;
    for (int ry = 0; ry < 16; ++ry) {
        for (int rx = 0; rx < 16; ++rx) {
            int dx = rx - 8;
            int dy = ry - 8;
            if (dx*dx + dy*dy <= 16) {
                p.fillRect(x + rx, y + ry, 1, 1, col);
            }
        }
    }

    // Taggar (svarta, om inte exploderad)
    if (!exploded) {
        // Axiala taggar: heldragna (t = 2..14, t+=1)
        for (int t = 2; t <= 14; ++t) {
            p.fillRect(x + 8, y + t, 1, 1, Theme::COLOR_BLACK);
            p.fillRect(x + t, y + 8, 1, 1, Theme::COLOR_BLACK);
        }
        // Diagonala: (4,4)→(12,12), (12,4)→(4,12)
        for (int t = 4; t <= 12; ++t) {
            p.fillRect(x + t, y + t, 1, 1, Theme::COLOR_BLACK);
            p.fillRect(x + 16 - t, y + t, 1, 1, Theme::COLOR_BLACK);
        }
        // Vit glans
        p.fillRect(x + 7, y + 6, 1, 1, Theme::COLOR_WHITE);
    }
    p.restore();
}

void TilePainter::drawWrongFlag(QPainter& p, int x, int y) {
    p.save();
    p.setClipRect(x, y, 16, 16, Qt::IntersectClip);
    // Rött kryss: pixlar (i,i) och (15-i,i) för i=3..12
    for (int i = 3; i <= 12; ++i) {
        p.fillRect(x + i, y + i, 1, 1, Theme::COLOR_RED);
        p.fillRect(x + 15 - i, y + i, 1, 1, Theme::COLOR_RED);
    }
    p.restore();
}

void TilePainter::drawDigit(QPainter& p, int x, int y, unsigned char digit) {
    p.save();
    p.setClipRect(x, y, 16, 16, Qt::IntersectClip);
    // 5x7 matris på (6,5) lokalt, i klassisk färg
    if (digit == 0 || digit > 8) {
        p.restore();
        return;
    }

    QColor color = Theme::DIGIT_COLORS[digit];
    const unsigned char* bits = DIGIT_BITMAPS[digit - 1];
    for (int row = 0; row < 7; ++row) {
        for (int col = 0; col < 5; ++col) {
            if (bits[row] & (1 << (4 - col))) {
                p.fillRect(x + 6 + col, y + 5 + row, 1, 1, color);
            }
        }
    }
    p.restore();
}
