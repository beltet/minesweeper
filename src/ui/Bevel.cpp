#include "Bevel.h"
#include "Theme.h"
#include <QPainter>

void Bevel::drawRaised(QPainter& p, QRect rect, int width) {
    // width = 1 eller 2. Rita ringar utifrån och in.
    for (int r = 0; r < width; ++r) {
        QColor light, dark;
        if (width == 2) {
            // Raised 2 px: ring 0 = vit/svart, ring 1 = c0/c0/grå
            if (r == 0) { light = Theme::COLOR_LIGHT; dark = Theme::COLOR_BLACK; }
            else        { light = Theme::COLOR_BACKGROUND; dark = Theme::COLOR_DARK; }
        } else {
            // Raised 1 px
            light = Theme::COLOR_LIGHT; dark = Theme::COLOR_DARK;
        }

        // Överkant + vänsterkant
        p.setPen(light);
        p.drawLine(rect.left(), rect.top(), rect.right(), rect.top());       // över
        p.drawLine(rect.left(), rect.top(), rect.left(), rect.bottom());    // vänster

        // Nederkant + högerkant
        p.setPen(dark);
        p.drawLine(rect.left(), rect.bottom(), rect.right(), rect.bottom()); // neder
        p.drawLine(rect.right(), rect.top(), rect.right(), rect.bottom());  // höger

        rect.adjust(1, 1, -1, -1);
    }
}

void Bevel::drawTileRaised(QPainter& p, QRect rect) {
    // 2 px vit (0xFF) överst/vänster, 2 px #808080 nederst/höger,
    // inre fyllning #C0C0C0.
    QColor white = QColor(0xFF, 0xFF, 0xFF);
    QColor gray8 = QColor(0x80, 0x80, 0x80);
    QColor fill  = QColor(0xC0, 0xC0, 0xC0);

    // Yttre ring (2 px): vit över/vänster, #808080 ner/höger
    p.setPen(gray8);
    p.drawLine(rect.left(), rect.bottom(), rect.right(), rect.bottom());
    p.drawLine(rect.right(), rect.top(), rect.right(), rect.bottom());
    p.setPen(white);
    p.drawLine(rect.left(), rect.top(), rect.right(), rect.top());
    p.drawLine(rect.left(), rect.top(), rect.left(), rect.bottom());

    // Inre ring (2 px): vit över/vänster, #808080 ner/höger
    rect.adjust(1, 1, -1, -1);
    p.setPen(gray8);
    p.drawLine(rect.left(), rect.bottom(), rect.right(), rect.bottom());
    p.drawLine(rect.right(), rect.top(), rect.right(), rect.bottom());
    p.setPen(white);
    p.drawLine(rect.left(), rect.top(), rect.right(), rect.top());
    p.drawLine(rect.left(), rect.top(), rect.left(), rect.bottom());

    // Fyll inre rektangel (#C0C0C0)
    rect.adjust(1, 1, -1, -1);
    p.fillRect(rect, fill);
}

void Bevel::drawSunken(QPainter& p, QRect rect, int width) {
    for (int r = 0; r < width; ++r) {
        QColor light, dark;
        if (width == 2) {
            if (r == 0) { light = Theme::COLOR_DARK; dark = Theme::COLOR_LIGHT; }
            else        { light = Theme::COLOR_BLACK; dark = Theme::COLOR_BACKGROUND; }
        } else {
            light = Theme::COLOR_DARK; dark = Theme::COLOR_LIGHT;
        }

        p.setPen(light);
        p.drawLine(rect.left(), rect.top(), rect.right(), rect.top());
        p.drawLine(rect.left(), rect.top(), rect.left(), rect.bottom());

        p.setPen(dark);
        p.drawLine(rect.left(), rect.bottom(), rect.right(), rect.bottom());
        p.drawLine(rect.right(), rect.top(), rect.right(), rect.bottom());

        rect.adjust(1, 1, -1, -1);
    }
}

void Bevel::drawBoardFrame(QPainter& p, QRect rect) {
    // 3 px ram enligt specen: ring 0,1,2
    auto rings = std::make_pair(
        std::array{Theme::BOARD_3_0.light, Theme::BOARD_3_1.light, Theme::BOARD_3_2.light},
        std::array{Theme::BOARD_3_0.dark, Theme::BOARD_3_1.dark, Theme::BOARD_3_2.dark}
    );

    for (int r = 0; r < 3; ++r) {
        p.setPen(rings.first[r]);
        p.drawLine(rect.left(), rect.top(), rect.right(), rect.top());
        p.drawLine(rect.left(), rect.top(), rect.left(), rect.bottom());

        p.setPen(rings.second[r]);
        p.drawLine(rect.left(), rect.bottom(), rect.right(), rect.bottom());
        p.drawLine(rect.right(), rect.top(), rect.right(), rect.bottom());

        rect.adjust(1, 1, -1, -1);
    }
}
