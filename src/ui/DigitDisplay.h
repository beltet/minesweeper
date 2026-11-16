#pragma once

#include <QPainter>
#include <QString>

class DigitDisplay {
public:
    // Rita ett enskilt 7-segment-tecken i lokal (localX, localY) inom en 13x23-cell.
    static void drawDigit(QPainter& p, int localX, int localY, char digit);

    // Rita hela displayen med text (högerjusterad).
    static void drawDisplay(QPainter& p, int x, int y, int w, int h, const QString& text);

    // Formatera tid för display (000–999)
    static QString formatTimer(int seconds);

    // Formatera minräknare (000–999 eller -01–-99)
    static QString formatMines(int count);
};
