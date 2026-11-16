#pragma once

#include <QRect>
#include <QPainter>
#include <QBitmap>
#include "Bevel.h"
#include "Theme.h"

enum class SmileyFace {
    Smile,    // leende
    Surprised,// förvånad
    Dead,     // död
    Win       // solglasögon
};

class SmileyButton {
public:
    // Rita hela 26x26-knappen. pressed=true = nedsänkt ram.
    static void drawButton(QPainter& p, QRect rect, SmileyFace face, bool pressed);

private:
    // Rita ansikte i lokal (fx, fy) — 19x19 area.
    static void drawFace(QPainter& p, int fx, int fy, SmileyFace face);
    static void drawPixel(QPainter& p, int x, int y);
    static void drawRect(QPainter& p, int x, int y, int w, int h);
};
