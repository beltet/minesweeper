#pragma once

#include <QRect>
#include <QColor>
#include <QString>
#include <QPainter>

// Ritning av upphöjda/nedsänkta ramar enligt UI_SPEC bevel-tabeller.
class Bevel {
public:
    // width=1 eller width=2. Rita upphöjd ram.
    static void drawRaised(QPainter& p, QRect rect, int width);

    // Ritad 16x16 ruta: 2 px vit över/vänster, 2 px #808080 ner/höger,
    // inre fyllning #C0C0C0. Används för spelrutor.
    static void drawTileRaised(QPainter& p, QRect rect);

    // width=1 eller width=2. Rita nedsänkt ram.
    static void drawSunken(QPainter& p, QRect rect, int width);

    // 3 px spelfältsram.
    static void drawBoardFrame(QPainter& p, QRect rect);
};
