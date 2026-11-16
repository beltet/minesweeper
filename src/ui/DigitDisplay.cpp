#include "DigitDisplay.h"
#include "Theme.h"
#include <QPainter>
#include <QString>
#include <QStringBuilder>
#include <algorithm>

// Segmentmappning: a=bit0, b=bit1, c=bit2, d=bit3, e=bit4, f=bit5, g=bit6
static const unsigned char SEGMENT_MAP[] = {
    0x3F, // 0 = abcdef
    0x06, // 1 = bc
    0x5B, // 2 = abdeg
    0x4F, // 3 = abcdg
    0x66, // 4 = bcfg
    0x6D, // 5 = acdfg
    0x7D, // 6 = acdefg
    0x07, // 7 = abc
    0x7F, // 8 = abcdefg
    0x6F, // 9 = abcdfg
};

void DigitDisplay::drawDigit(QPainter& p, int localX, int localY, char digit) {
    // localX..localX+12, localY..localY+22 — 13x23 cell
    // Handle '-' explicitly (only segment g lit). Reject all other non-digits.
    unsigned char mask;
    if (digit == '-') {
        mask = 1 << 6;  // only segment g (middle) lit
    } else if (digit >= '0' && digit <= '9') {
        mask = SEGMENT_MAP[digit - '0'];
    } else {
        // Unknown character — draw nothing (no indexing).
        return;
    }

    // Rita först alla 7 släckta segment (heldragna rektanglar, #400000),
    // sedan täck de tänta med #FF0000.
    // 13x23 cell — segment är 2 px tjocka med 1 px mellanrum (klassisk Minesweeper).
    for (int s = 0; s < 7; ++s) {
        QRect seg;
        switch (s) {
            case 0: seg = QRect(3,  1, 7, 2); break;  // a (överst)
            case 1: seg = QRect(11, 4, 2, 6); break;  // b (övre höger)
            case 2: seg = QRect(11, 13, 2, 6); break; // c (nedre höger)
            case 3: seg = QRect(3, 20, 7, 2); break;  // d (nederst)
            case 4: seg = QRect(0, 13, 2, 6); break;  // e (nedre vänster)
            case 5: seg = QRect(0, 4, 2, 6); break;   // f (övre vänster)
            case 6: seg = QRect(3, 10, 7, 2); break;  // g (mitt)
        }
        seg.translate(localX, localY);

        bool active = (mask & (1 << s));
        p.fillRect(seg, active ? Theme::COLOR_SEGMENT_ON : Theme::COLOR_SEGMENT_OFF);
    }
}

void DigitDisplay::drawDisplay(QPainter& p, int x, int y, int w, int h, const QString& text) {
    // Klipp så inga segment ritas utanför display-rectangeln.
    p.save();
    p.setClipRect(x, y, w, h, Qt::IntersectClip);

    // text är 2-3 tecken (000-999 eller -01--99)
    // Rita svart bakgrund
    p.fillRect(x, y, w, h, Theme::COLOR_DISPLAY_BG);

    // Högerjustera tecknen i displayytan
    // Varje tecken är 13px brett, gap = (w - textLen*13) / 2
    int gap = (w - text.length() * 13) / 2;
    if (gap < 0) gap = 0;

    for (int i = 0; i < text.length(); ++i) {
        drawDigit(p, x + gap + i * 13, y, text[i].toLatin1());
    }

    p.restore();
}

QString DigitDisplay::formatTimer(int seconds) {
    int v = std::clamp(seconds, 0, 999);
    return QString("%1").arg(v, 3, 10, QChar('0'));
}

QString DigitDisplay::formatMines(int count) {
    if (count >= 0) {
        return QString("%1").arg(std::clamp(count, 0, 999), 3, 10, QChar('0'));
    } else {
        // Negativ: exakt "-XX" där XX = 01..99
        int v = std::clamp(count, -99, -1);
        return "-" + QString("%1").arg(-v, 2, 10, QChar('0'));
    }
}
