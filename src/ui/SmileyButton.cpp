#include "SmileyButton.h"
#include "Theme.h"
#include <QPainter>

// Smiley ansiktsdata — alla koordinater i ansiktets 19x19-koordinatsystem (0..18)
// Smiley-knapp är 26x26. Ansiktet börjar på (3,3) i knappen.
// Nedtryckt: hela ansiktet förskjuts (1,1).

void SmileyButton::drawFace(QPainter& p, int faceX, int faceY, SmileyFace face) {
    // Rita cirkel: centrum (9,9), radie 9 (svart kontur), radie 8 (gul fyllnad)
    // Alla koordinater är relativa till ansiktets (0,0)
    constexpr int CX = 9;
    constexpr int CY = 9;

    for (int y = 0; y < 19; ++y) {
        for (int x = 0; x < 19; ++x) {
            int dx = x - CX;
            int dy = y - CY;
            int r2 = dx*dx + dy*dy;
            // Inner circle: yellow fill (radius 8 → r²≤64)
            if (r2 <= 64) {
                p.setPen(QColor(255, 255, 0));
                p.drawPoint(faceX + x, faceY + y);
            } else if (r2 <= 81) {
                // Outer circle: black outline (radius 9 → r²≤81)
                p.setPen(QColor(0, 0, 0));
                p.drawPoint(faceX + x, faceY + y);
            }
        }
    }

    // Detaljer (svarta pixlar)
    switch (face) {
        case SmileyFace::Smile:
            drawRect(p, faceX + 6, faceY + 6, 2, 3);   // vänstra ögat
            drawRect(p, faceX + 11, faceY + 6, 2, 3);  // högra ögat
            // Mun: (5,12)(6,13)(7,14)(8,14)(9,14)(10,14)(11,14)(12,13)(13,12)
            drawPixel(p, faceX + 5,  faceY + 12);
            drawPixel(p, faceX + 6,  faceY + 13);
            drawPixel(p, faceX + 7,  faceY + 14);
            drawPixel(p, faceX + 8,  faceY + 14);
            drawPixel(p, faceX + 9,  faceY + 14);
            drawPixel(p, faceX + 10, faceY + 14);
            drawPixel(p, faceX + 11, faceY + 14);
            drawPixel(p, faceX + 12, faceY + 13);
            drawPixel(p, faceX + 13, faceY + 12);
            break;

        case SmileyFace::Surprised:
            drawRect(p, faceX + 6, faceY + 6, 2, 3);
            drawRect(p, faceX + 11, faceY + 6, 2, 3);
            // Mun: (8,12)(9,12)(10,12)(7,13)(11,13)(7,14)(11,14)(8,15)(9,15)(10,15)
            drawPixel(p, faceX + 8,  faceY + 12);
            drawPixel(p, faceX + 9,  faceY + 12);
            drawPixel(p, faceX + 10, faceY + 12);
            drawPixel(p, faceX + 7,  faceY + 13);
            drawPixel(p, faceX + 11, faceY + 13);
            drawPixel(p, faceX + 7,  faceY + 14);
            drawPixel(p, faceX + 11, faceY + 14);
            drawPixel(p, faceX + 8,  faceY + 15);
            drawPixel(p, faceX + 9,  faceY + 15);
            drawPixel(p, faceX + 10, faceY + 15);
            break;

        case SmileyFace::Dead:
            // X-ögon: för x-ursprung 5 och 11, (x+i,6+i) och (x+2-i,6+i) för i=0..2
            for (int ox : {5, 11}) {
                for (int i = 0; i < 3; ++i) {
                    drawPixel(p, faceX + ox + i,     faceY + 6 + i);
                    drawPixel(p, faceX + ox + 2 - i, faceY + 6 + i);
                }
            }
            // Mun: (6,14)(7,13)(8,13)(9,13)(10,13)(11,13)(12,14)
            drawPixel(p, faceX + 6,  faceY + 14);
            drawPixel(p, faceX + 7,  faceY + 13);
            drawPixel(p, faceX + 8,  faceY + 13);
            drawPixel(p, faceX + 9,  faceY + 13);
            drawPixel(p, faceX + 10, faceY + 13);
            drawPixel(p, faceX + 11, faceY + 13);
            drawPixel(p, faceX + 12, faceY + 14);
            break;

        case SmileyFace::Win:
            // Solglasögon: svarta rektanglar (3,6,5,3) och (11,6,5,3), brygga (8,7,3,1)
            drawRect(p, faceX + 3,  faceY + 6, 5, 3);
            drawRect(p, faceX + 11, faceY + 6, 5, 3);
            drawRect(p, faceX + 8,  faceY + 7, 3, 1);
            // Mun = samma som leende
            drawPixel(p, faceX + 5,  faceY + 12);
            drawPixel(p, faceX + 6,  faceY + 13);
            drawPixel(p, faceX + 7,  faceY + 14);
            drawPixel(p, faceX + 8,  faceY + 14);
            drawPixel(p, faceX + 9,  faceY + 14);
            drawPixel(p, faceX + 10, faceY + 14);
            drawPixel(p, faceX + 11, faceY + 14);
            drawPixel(p, faceX + 12, faceY + 13);
            drawPixel(p, faceX + 13, faceY + 12);
            break;
    }
}

void SmileyButton::drawButton(QPainter& p, QRect rect, SmileyFace face, bool pressed) {
    // Klipp så att inget ritas utanför knappens rektangel.
    p.save();
    p.setClipRect(rect, Qt::IntersectClip);

    if (pressed) {
        Bevel::drawSunken(p, rect, 2);
    } else {
        Bevel::drawRaised(p, rect, 2);
    }

    // Ansiktets position
    int fx = rect.x() + Theme::FACE_OFFSET + (pressed ? 1 : 0);
    int fy = rect.y() + Theme::FACE_OFFSET + (pressed ? 1 : 0);

    drawFace(p, fx, fy, face);

    p.restore();
}

void SmileyButton::drawPixel(QPainter& p, int x, int y) {
    // fillRect istället för drawRect med 1×1 — entydig täckning utan
    // drawPoint/drawRect-ränder som kan läcka pixlar vid sub-pixel-justering.
    p.fillRect(x, y, 1, 1, QColor(0, 0, 0));
}

void SmileyButton::drawRect(QPainter& p, int x, int y, int w, int h) {
    p.fillRect(x, y, w, h, QColor(0, 0, 0));
}
