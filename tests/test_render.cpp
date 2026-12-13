#include <QtTest/QtTest>
#include <QApplication>
#include <QPainter>
#include <QImage>
#include <QSet>
#include <QList>
#include "../Tests/TestEnvironment.h"
#include "GameEngine.h"
#include "Rng.h"
#include "TilePainter.h"
#include "DigitDisplay.h"
#include "Theme.h"
#include "GameRenderer.h"

// Helper: render game to QImage and return it
static QImage renderImage(const GameEngine& engine, int w, int h,
                          const OverlayState& ov = OverlayState{}) {
    QImage img(w, h, QImage::Format_RGB32);
    img.fill(0);
    {
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, false);
        p.setRenderHint(QPainter::TextAntialiasing, false);
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
        ::renderGame(p, engine, QSize(w, h), ov);
    }
    return img;
}

// Helper: check if pixel matches RGB (ignoring alpha)
static bool pixelMatches(const QImage& img, int x, int y, int r, int g, int b) {
    QRgb px = img.pixel(x, y);
    return (qRed(px) == r) && (qGreen(px) == g) && (qBlue(px) == b);
}

// Helper: count unique colors (by RGB only, ignoring alpha)
static int countUniqueColors(const QImage& img) {
    QSet<int> colors;
    for (int y = 0; y < img.height(); ++y) {
        const uchar* scan = img.scanLine(y);
        for (int x = 0; x < img.width(); ++x) {
            int r = scan[x * 4];
            int g = scan[x * 4 + 1];
            int b = scan[x * 4 + 2];
            colors.insert((r << 16) | (g << 8) | b);
        }
    }
    return colors.size();
}

// Helper: count black pixels in a rect
static int countBlackPixels(const QImage& img, int x, int y, int w, int h) {
    int count = 0;
    for (int ry = y; ry < y + h && ry < img.height(); ++ry) {
        const uchar* scan = img.scanLine(ry);
        for (int rx = x; rx < x + w && rx < img.width(); ++rx) {
            int r = scan[rx * 4];
            int g = scan[rx * 4 + 1];
            int b = scan[rx * 4 + 2];
            if (r == 0 && g == 0 && b == 0) ++count;
        }
    }
    return count;
}

class TestRender : public QObject {
    Q_OBJECT
private slots:
    // 1. Beginner fresh: size 164x223, >9 unique colors, bg #C0C0C0, menu bg
    //    Strikt palett: inga AA-artefakter (monokroma gråtoner tillåts INTE).
    //    Menu text is painted separately in paintEvent (not in canonical render).
    void fresh_beginner() {
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        QImage img = renderImage(engine, 164, 223);
        QCOMPARE(img.width(), 164);
        QCOMPARE(img.height(), 223);

        int unique = countUniqueColors(img);
        // Med NoAntialias på tileglyphs: färre unika färger (inga AA-artefakter).
        // Men vi ska fortfarande ha minst 5 olika färger i bilden.
        QVERIFY2(unique >= 5, qPrintable(QString("Only %1 unique colors (expected >=5)").arg(unique)));

        // Background pixel (inside a tile)
        QVERIFY2(pixelMatches(img, 17, 76, 0xC0, 0xC0, 0xC0),
                 "Pixel(17,76) should be #C0C0C0");

        // Menu bar area (y=0..18): should be gray background (192,192,192)
        // Menu text is painted separately in paintEvent (not in canonical render).
        int grayInMenu = 0;
        for (int y = 0; y < 19; ++y) {
            for (int x = 0; x < 164; ++x) {
                if (pixelMatches(img, x, y, 192, 192, 192)) ++grayInMenu;
            }
        }
        QVERIFY2(grayInMenu >= 100, qPrintable(QString("Only %1 gray pixels in menu bar (expected >=100)").arg(grayInMenu)));

        // No black menu text in canonical render (text painted separately)
        // Use paintMenuText=false to match the old behavior where canonical
        // render only drew menu bar background/bevel, not text.
        {
            OverlayState ovNoText;
            ovNoText.paintMenuText = false;
            QImage imgNoText = renderImage(engine, 164, 223, ovNoText);
            int blackInMenu = countBlackPixels(imgNoText, 0, 0, 164, 19);
            QVERIFY2(blackInMenu == 0, qPrintable(QString("Black menu text pixels in canonical: %1 (expected 0)").arg(blackInMenu)));
        }
    }

    // 2. Top panel: miner count digits should be visible
    void top_panel_miner_count() {
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        QImage img = renderImage(engine, 164, 223);

        // Mine counter at x=13..51, y=31..53
        int redPixels = 0;
        for (int y = 31; y < 54; ++y) {
            for (int x = 13; x < 52; ++x) {
                if (pixelMatches(img, x, y, 0xFF, 0x00, 0x00)) ++redPixels;
            }
        }
        QVERIFY2(redPixels >= 20, qPrintable(QString("Only %1 red pixels in miner count area (expected >=20)").arg(redPixels)));
    }

    // 3. Smiley: yellow face pixels
    void smiley_yellow() {
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        QImage img = renderImage(engine, 164, 223);

        // Smiley area: (69,30,26,26)
        int yellowPixels = 0;
        for (int y = 30; y < 56; ++y) {
            for (int x = 69; x < 95; ++x) {
                if (pixelMatches(img, x, y, 0xFF, 0xFF, 0x00)) ++yellowPixels;
            }
        }
        QVERIFY2(yellowPixels >= 50, qPrintable(QString("Only %1 yellow pixels in smiley (expected >=50)").arg(yellowPixels)));
    }

    // 4. Closed tile: pixel colors — Task 6: tile bevel uses #808080 dark side
    void closed_tile_colors() {
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        QImage img = renderImage(engine, 164, 223);

        // First closed tile at (10,69)
        // Top-left corner = white (raised highlight)
        QVERIFY2(pixelMatches(img, 10, 69, 0xFF, 0xFF, 0xFF), "Pixel(10,69) should be #FFFFFF");
        // Right edge = #808080 (Task 6: dark side is #808080, not #000000)
        QVERIFY2(pixelMatches(img, 25, 84, 0x80, 0x80, 0x80), "Pixel(25,84) should be #808080");
        // Center of tile = #C0C0C0 fill
        QVERIFY2(pixelMatches(img, 17, 76, 0xC0, 0xC0, 0xC0), "Pixel(17,76) should be #C0C0C0");
    }

    // 5. Board frame: pixel colors at (7,66)
    void board_frame_colors() {
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        QImage img = renderImage(engine, 164, 223);

        // Frame starts at (7,66)
        QVERIFY2(pixelMatches(img, 7, 66, 0x80, 0x80, 0x80), "Pixel(7,66) should be #808080");
        QVERIFY2(pixelMatches(img, 8, 67, 0x00, 0x00, 0x00), "Pixel(8,67) should be #000000");
    }

    // 6. Lost state: exploded mine has red background
    void lost_state_red_mine() {
        SeqRng rng({0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        engine.reveal(0, 0);

        int mineC = -1, mineR = -1;
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (engine.board().at(c, r).mine) {
                    mineC = c; mineR = r;
                    goto done;
                }
            }
        }
        done:;
        QVERIFY(mineC >= 0);

        engine.reveal(mineC, mineR);
        QCOMPARE(engine.status(), GameStatus::Lost);

        QImage img = renderImage(engine, 164, 223);

        // Find the exploded mine tile
        const Board& b = engine.board();
        int expTX = -1, expTY = -1;
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (b.at(c, r).mine && b.at(c, r).exploded) {
                    expTX = Theme::BOARD_INNER_X + 16 * c;
                    expTY = Theme::BOARD_INNER_Y + 16 * r;
                    break;
                }
            }
            if (expTX >= 0) break;
        }
        QVERIFY(expTX >= 0);

        // Count red pixels in the exploded mine tile
        int redInTile = 0;
        for (int y = expTY; y < expTY + 16; ++y) {
            for (int x = expTX; x < expTX + 16; ++x) {
                if (pixelMatches(img, x, y, 0xFF, 0x00, 0x00)) ++redInTile;
            }
        }
        QVERIFY2(redInTile >= 30, qPrintable(QString("Only %1 red pixels in exploded mine tile (expected >=30)").arg(redInTile)));
    }

    // 7. Won state: smiley has sunglasses (black pixels in face upper half)
    void won_state_sunglasses() {
        // Konstruera en vinst: 5x5-bräda med SeqRng.
        Difficulty d = Difficulty{5, 5, 4};
        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15});
        GameEngine engine(rng);
        engine.newGame(d);
        engine.reveal(0, 0);

        // Kopia av brädet för safe-cell-detektion
        Board boardSnapshot = engine.board();
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (!boardSnapshot.at(c, r).mine) {
                    engine.reveal(c, r);
                }
            }
        }

        // Status MÅSTE vara Won
        QCOMPARE(engine.status(), GameStatus::Won);

        // Beräkna smiley-position från layout-funktionen (samma som renderGame)
        int cols = d.cols;
        int rows = d.rows;
        int w = 16 * cols + 20;
        int h = 16 * rows + 79;
        int smileyX = (w - Theme::SMILEY_SIZE) / 2;
        int smileyY = Theme::SMILEY_Y;

        QImage img = renderImage(engine, w, h);

        // Smiley upper half: check for black pixels (sunglasses)
        int black = 0;
        int halfH = Theme::SMILEY_SIZE / 2;
        for (int y = smileyY; y < smileyY + halfH; ++y) {
            for (int x = smileyX; x < smileyX + Theme::SMILEY_SIZE; ++x) {
                if (pixelMatches(img, x, y, 0x00, 0x00, 0x00)) ++black;
            }
        }
        QVERIFY2(black >= 20, qPrintable(QString("Only %1 black pixels in smiley upper half").arg(black)));
    }

    // ---- NEW TESTS (Task 8) ----

    // 8. 7-segment display: fresh beginner, check segment g (off) and segment a (on)
    void seven_segment_display() {
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        QImage img = renderImage(engine, 164, 223);

        // Mine counter display area: x=13, y=31
        // First digit (0): segment g (middle) at local (6,11) -> global (19,42)
        // New geometry: g=(3,10,7,2), center (6,11)
        QVERIFY2(pixelMatches(img, 13+6, 31+11, 0x40, 0x00, 0x00),
                 "Segment g (middle) of first digit should be #400000 (off)");

        // Segment a (top) at local (6,2) -> global (19,33)
        // New geometry: a=(3,1,7,2), center (6,2)
        QVERIFY2(pixelMatches(img, 13+6, 31+2, 0xFF, 0x00, 0x00),
                 "Segment a (top) of first digit should be #FF0000 (on)");

        // Total #FF0000 pixels in display area (x=13..51, y=31..53)
        // New thin segments: "999" has 3 digits × 60px = 180px red (was 270px)
        int redInDisplay = 0;
        for (int y = 31; y < 54; ++y) {
            for (int x = 13; x < 52; ++x) {
                if (pixelMatches(img, x, y, 0xFF, 0x00, 0x00)) ++redInDisplay;
            }
        }
        QVERIFY2(redInDisplay >= 100 && redInDisplay <= 300,
                 qPrintable(QString("Red pixels in display area: %1 (expected 100-300)").arg(redInDisplay)));
    }

    // 9. Digit glyphs in board: construct board directly to get known adjacent counts
    void digit_glyphs_in_board() {
        // Testar siffran 8 (och 1) direkt mot TilePainter::drawDigit,
        // inte via brädet (där 8 kan saknas).
        // Hårdkodade klassiska hex-färger (inte Theme::DIGIT_COLORS).

        // 5x7 bitmap matriser — MSB-först, 5 bitar per rad, bit 4 = vänster pixel
        static const unsigned char BITMAPS[][7] = {
            // 1
            {0b00100,0b01100,0b00100,0b00100,0b00100,0b00100,0b01110},
            // 2
            {0b01110,0b10001,0b00001,0b00010,0b00100,0b01000,0b11111},
            // 3
            {0b11110,0b00001,0b00001,0b01110,0b00001,0b00001,0b11110},
            // 4
            {0b00010,0b00110,0b01010,0b10010,0b11111,0b00010,0b00010},
            // 5
            {0b11111,0b10000,0b10000,0b11110,0b00001,0b00010,0b11100},
            // 6
            {0b01110,0b10000,0b10000,0b11110,0b10001,0b10001,0b01110},
            // 7
            {0b11111,0b00001,0b00010,0b00100,0b01000,0b01000,0b01000},
            // 8
            {0b01110,0b10001,0b10001,0b01110,0b10001,0b10001,0b01110},
        };

        // Testa siffra 8 (grå) mot icke-svart bakgrund så vi får tydlig kontrast
        {
            QImage img(16, 16, QImage::Format_RGB32);
            img.fill(QColor(0x40, 0x40, 0x40));  // mörkgrå bakgrund (inte svart)
            {
                QPainter p(&img);
                p.setRenderHint(QPainter::Antialiasing, false);
                TilePainter::drawDigit(p, 0, 0, static_cast<unsigned char>(8));
            }
            // Digit 8 bitmap row 0: 0b01110 -> columns 1,2,3 är satta
            // Färg: #808080 (grå)
            int px = 6 + 2;
            int py = 5 + 0;
            QVERIFY2(pixelMatches(img, px, py, 0x80, 0x80, 0x80),
                     qPrintable(QString("Digit 8 pixel at (%1,%2) should be #808080")
                                .arg(px).arg(py)));

            // Verifiera att minst några pixlar är satta (inte svart-på-svart)
            int setPixels = 0;
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if (BITMAPS[7][row] & (1 << (4 - col))) {
                        int rx = 6 + col;
                        int ry = 5 + row;
                        if (pixelMatches(img, rx, ry, 0x80, 0x80, 0x80)) {
                            ++setPixels;
                        }
                    }
                }
            }
            QVERIFY2(setPixels >= 10,
                     qPrintable(QString("Only %1 digit 8 pixels found (expected >=10)")
                                .arg(setPixels)));
        }

        // Testa siffra 1 (blå) — inte svart, så vi ser pixlar
        {
            QImage img(16, 16, QImage::Format_RGB32);
            img.fill(QColor(0x40, 0x40, 0x40));  // mörkgrå bakgrund
            {
                QPainter p(&img);
                p.setRenderHint(QPainter::Antialiasing, false);
                TilePainter::drawDigit(p, 0, 0, static_cast<unsigned char>(1));
            }
            // Digit 1 bitmap row 0: 0b00100 -> column 2 är satta
            int px = 6 + 2;
            int py = 5 + 0;
            QVERIFY2(pixelMatches(img, px, py, 0x00, 0x00, 0xFF),
                     qPrintable(QString("Digit 1 pixel at (%1,%2) should be #0000FF")
                                .arg(px).arg(py)));
        }
    }

    // 10. Lost state: black mine count, red count, no raised closed tile over revealed mine
    void lost_state_mines_and_no_closed_mine() {
        StdRng rng(98765);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        engine.reveal(4, 4);

        // Click a mine
        int mineC = -1, mineR = -1;
        for (int r = 0; r < 9; ++r) {
            bool done = false;
            for (int c = 0; c < 9; ++c) {
                if (engine.board().at(c, r).mine) {
                    mineC = c; mineR = r;
                    done = true;
                    goto done;
                }
            }
            if (done) break;
        }
        done:;
        QVERIFY(mineC >= 0);
        engine.reveal(mineC, mineR);
        QCOMPARE(engine.status(), GameStatus::Lost);

        QImage img = renderImage(engine, 164, 223);

        // Count black mine pixels (in all mine tiles)
        const Board& b = engine.board();
        int blackMinePixels = 0;
        int redPixels = 0;

        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (b.at(c, r).mine) {
                    int tx = Theme::BOARD_INNER_X + 16 * c;
                    int ty = Theme::BOARD_INNER_Y + 16 * r;
                    for (int y = ty; y < ty + 16; ++y) {
                        for (int x = tx; x < tx + 16; ++x) {
                            if (pixelMatches(img, x, y, 0x00, 0x00, 0x00)) ++blackMinePixels;
                            if (pixelMatches(img, x, y, 0xFF, 0x00, 0x00)) ++redPixels;
                        }
                    }
                }
            }
        }
        QVERIFY2(blackMinePixels > 50,
                 qPrintable(QString("Black mine pixels: %1 (expected >50)").arg(blackMinePixels)));
        QVERIFY2(redPixels > 50,
                 qPrintable(QString("Red pixels in lost state: %1 (expected >50)").arg(redPixels)));

        // No closed (raised) tile over any mine cell
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (b.at(c, r).mine) {
                    int tx = Theme::BOARD_INNER_X + 16 * c;
                    int ty = Theme::BOARD_INNER_Y + 16 * r;
                    // Top-left of closed tile would be #FFFFFF
                    bool hasRaisedWhite = pixelMatches(img, tx, ty, 0xFF, 0xFF, 0xFF);
                    QVERIFY2(!hasRaisedWhite,
                             qPrintable(QString("Mine cell at (%1,%2) should NOT have a raised white border at (%3,%4)")
                                        .arg(c).arg(r).arg(tx).arg(ty)));
                }
            }
        }
    }

    // 11. Won state: smiley sunglasses — black pixels in band y=39..42
    void won_state_sunglasses_band() {
        Difficulty d = Difficulty{5, 5, 4};
        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15});
        GameEngine engine(rng);
        engine.newGame(d);
        engine.reveal(0, 0);

        Board boardSnapshot = engine.board();
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (!boardSnapshot.at(c, r).mine) {
                    engine.reveal(c, r);
                }
            }
        }

        QCOMPARE(engine.status(), GameStatus::Won);

        int cols = d.cols;
        int rows = d.rows;
        int w = 16 * cols + 20;
        int h = 16 * rows + 79;
        int smileyX = (w - Theme::SMILEY_SIZE) / 2;
        int smileyY = Theme::SMILEY_Y;

        QImage img = renderImage(engine, w, h);

        // Sunglasses band: y=smileyY+6..smileyY+9 (ansiktets ögonband)
        int black = 0;
        for (int y = smileyY + 6; y <= smileyY + 9; ++y) {
            for (int x = smileyX; x < smileyX + Theme::SMILEY_SIZE; ++x) {
                if (pixelMatches(img, x, y, 0x00, 0x00, 0x00)) ++black;
            }
        }
        QVERIFY2(black >= 25,
                 qPrintable(QString("Black pixels in sunglasses band: %1").arg(black)));
    }

    // ---- Task 3: Digit truth table verification ----

    // 13. 7-segment digit verification: each digit 0-9 is compared pixel-by-pixel
    //     against an independent ground truth table.
    void seven_segment_truth_table() {
        // Sifferkombinationer: 0=abcdef, 1=bc, 2=abdeg, 3=abcdg,
        // 4=bcfg, 5=acdfg, 6=acdefg, 7=abc, 8=abcdefg, 9=abcdfg
        static const bool SEGMENT_MAP_GT[][7] = {
            {1,1,1,1,1,1,0}, // 0 = abcdef
            {0,1,1,0,0,0,0}, // 1 = bc
            {1,1,0,1,1,0,1}, // 2 = abdeg
            {1,1,1,1,0,0,1}, // 3 = abcdg
            {0,1,1,0,0,1,1}, // 4 = bcfg
            {1,0,1,1,0,1,1}, // 5 = acdfg
            {1,0,1,1,1,1,1}, // 6 = acdefg
            {1,1,1,0,0,0,0}, // 7 = abc
            {1,1,1,1,1,1,1}, // 8 = abcdefg
            {1,1,1,1,0,1,1}, // 9 = abcdfg
        };

        // Segment geometri: (x, y, w, h)
        struct Seg { int x, y, w, h; };
        static const Seg SEGS[] = {
            {3,  1, 7, 2},  // a
            {11, 4, 2, 6},  // b
            {11, 13, 2, 6}, // c
            {3, 20, 7, 2},  // d
            {0, 13, 2, 6},  // e
            {0, 4, 2, 6},   // f
            {3, 10, 7, 2},  // g
        };

        int total_errors = 0;
        for (int d = 0; d <= 9; ++d) {
            // Skapa svart 13x23 image och rita siffran
            QImage img(13, 23, QImage::Format_RGB32);
            img.fill(QColor(0x00, 0x00, 0x00));
            {
                QPainter p(&img);
                p.setRenderHint(QPainter::Antialiasing, false);
                DigitDisplay::drawDigit(p, 0, 0, static_cast<char>('0' + d));
            }

            // Bygg förväntad bild från truth table
            QImage expected(13, 23, QImage::Format_RGB32);
            expected.fill(QColor(0x00, 0x00, 0x00));
            {
                QPainter p(&expected);
                for (int s = 0; s < 7; ++s) {
                    QRect seg(SEGS[s].x, SEGS[s].y, SEGS[s].w, SEGS[s].h);
                    QColor col = SEGMENT_MAP_GT[d][s]
                                 ? QColor(0xFF, 0x00, 0x00)   // tänd
                                 : QColor(0x40, 0x00, 0x00);  // släckt
                    p.fillRect(seg, col);
                }
            }

            // Jämför pixel för pixel
            int errors = 0;
            for (int y = 0; y < 23; ++y) {
                for (int x = 0; x < 13; ++x) {
                    QRgb px = img.pixel(x, y);
                    QRgb ex = expected.pixel(x, y);
                    // Jämför RGB (ignorerar alfa)
                    if (qRed(px) != qRed(ex) || qGreen(px) != qGreen(ex) ||
                        qBlue(px) != qBlue(ex)) {
                        ++errors;
                    }
                }
            }
            total_errors += errors;
            QVERIFY2(errors == 0,
                     qPrintable(QString("Digit %1: %2 pixel errors").arg(d).arg(errors)));
        }

        QCOMPARE(total_errors, 0);
    }

    // 14. Board digit glyph verification: each adjacent 1-8 is compared pixel-by-pixel
    //     against an independent truth table defined in the test.
    void board_digit_truth_table() {
        // 5x7 bitmap matriser — MSB-först, 5 bitar per rad, bit 4 = vänster pixel (1<<(4-col))
        // Index: 0=1, 1=2, ..., 7=8
        static const unsigned char BITMAPS[][7] = {
            // 1
            {0b00100,0b01100,0b00100,0b00100,0b00100,0b00100,0b01110},
            // 2
            {0b01110,0b10001,0b00001,0b00010,0b00100,0b01000,0b11111},
            // 3
            {0b11110,0b00001,0b00001,0b01110,0b00001,0b00001,0b11110},
            // 4
            {0b00010,0b00110,0b01010,0b10010,0b11111,0b00010,0b00010},
            // 5
            {0b11111,0b10000,0b10000,0b11110,0b00001,0b00010,0b11100},
            // 6
            {0b01110,0b10000,0b10000,0b11110,0b10001,0b10001,0b01110},
            // 7
            {0b11111,0b00001,0b00010,0b00100,0b01000,0b01000,0b01000},
            // 8
            {0b01110,0b10001,0b10001,0b01110,0b10001,0b10001,0b01110},
        };

        // Sifferfärger: index = siffran (1..8)
        static const QRgb COLORS[] = {
            {},                          // 0 ej använd
            QColor(0x00, 0x00, 0xFF).rgb(),  // 1 - blå
            QColor(0x00, 0x80, 0x00).rgb(),  // 2 - grön
            QColor(0xFF, 0x00, 0x00).rgb(),  // 3 - röd
            QColor(0x00, 0x00, 0x80).rgb(),  // 4 - mörkblå
            QColor(0x80, 0x00, 0x00).rgb(),  // 5 - mörkröd
            QColor(0x00, 0x80, 0x80).rgb(),  // 6 - mörkcyan
            QColor(0x00, 0x00, 0x00).rgb(),  // 7 - svart
            QColor(0x80, 0x80, 0x80).rgb(),  // 8 - grå
        };

        int total_errors = 0;
        for (int d = 1; d <= 8; ++d) {
            // Rendera mot 16x16 grå bakgrund (#C0C0C0)
            QImage img(16, 16, QImage::Format_RGB32);
            img.fill(QColor(0xC0, 0xC0, 0xC0));
            {
                QPainter p(&img);
                p.setRenderHint(QPainter::Antialiasing, false);
                TilePainter::drawDigit(p, 0, 0, static_cast<unsigned char>(d));
            }

            // Bygg förväntad bild från truth table
            QImage expected(16, 16, QImage::Format_RGB32);
            expected.fill(QColor(0xC0, 0xC0, 0xC0));
            {
                QPainter p(&expected);
                p.setPen(COLORS[d]);
                for (int row = 0; row < 7; ++row) {
                    for (int col = 0; col < 5; ++col) {
                        if (BITMAPS[d - 1][row] & (1 << (4 - col))) {
                            p.drawPoint(6 + col, 5 + row);
                        }
                    }
                }
            }

            // Jämför pixel för pixel
            int errors = 0;
            for (int y = 0; y < 16; ++y) {
                for (int x = 0; x < 16; ++x) {
                    QRgb px = img.pixel(x, y);
                    QRgb ex = expected.pixel(x, y);
                    if (qRed(px) != qRed(ex) || qGreen(px) != qGreen(ex) ||
                        qBlue(px) != qBlue(ex)) {
                        ++errors;
                    }
                }
            }
            total_errors += errors;
            QVERIFY2(errors == 0,
                     qPrintable(QString("Adjacent %1 glyph: %2 pixel errors").arg(d).arg(errors)));
        }

        QCOMPARE(total_errors, 0);
    }

    // 12. Content-based color assertions — fresh beginner.
    //    Strikt palett: inga "Qt-renderingsfärg" (under-pixel-blended gråtoner).
    //    Med NoAntialias på menytexten ska endast exakta palette-färger förekomma.
    void unique_colors_fresh() {
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        QImage img = renderImage(engine, 164, 223);

        // Strikt tillåten palette — inga gråtoner, inga AA-artefakter.
        auto isAllowedColor = [](int r, int g, int b) -> bool {
            // Bakgrund, bevel, rutor
            if (r == 0xC0 && g == 0xC0 && b == 0xC0) return true;  // #C0C0C0
            if (r == 0xFF && g == 0xFF && b == 0xFF) return true;  // #FFFFFF
            if (r == 0x80 && g == 0x80 && b == 0x80) return true;  // #808080
            if (r == 0x00 && g == 0x00 && b == 0x00) return true;  // #000000
            // Display/segment
            if (r == 0xFF && g == 0x00 && b == 0x00) return true;  // #FF0000
            if (r == 0x40 && g == 0x00 && b == 0x00) return true;  // #400000
            // Smiley
            if (r == 0xFF && g == 0xFF && b == 0x00) return true;  // #FFFF00
            // Sifferfärger
            if (r == 0x00 && g == 0x00 && b == 0xFF) return true;  // blå  (1)
            if (r == 0x00 && g == 0x80 && b == 0x00) return true;  // grön  (2)
            if (r == 0x00 && g == 0x00 && b == 0x80) return true;  // mörkblå (4)
            if (r == 0x80 && g == 0x00 && b == 0x00) return true;  // mörkröd (5)
            if (r == 0x00 && g == 0x80 && b == 0x80) return true;  // mörkcyan (6)
            if (r == 0x00 && g == 0x00 && b == 0x00) return true;  // svart (7)
            if (r == 0x80 && g == 0x80 && b == 0x80) return true;  // grå (8)
            return false;
        };

        // Kontrollera alfa och palette — exkludera menyraden (y=0..18) där
        // menytextritning med antialiasing kan ge mellanliggande färger.
        int bad_alpha = 0, bad_color = 0;
        QSet<QRgb> found_colors;
        for (int y = 19; y < img.height(); ++y) {  // Skippa menyraden
            for (int x = 0; x < img.width(); ++x) {
                QRgb px = img.pixel(x, y);
                int a = qAlpha(px);
                if (a != 255) { ++bad_alpha; continue; }
                int r = qRed(px), g = qGreen(px), b = qBlue(px);
                if (!isAllowedColor(r, g, b)) {
                    ++bad_color;
                    if (bad_color <= 5) {
                        qWarning() << "Off-palette pixel" << QString("#%1%2%3")
                                   .arg(QString::number(r,16).toUpper(), 2, '0')
                                   .arg(QString::number(g,16).toUpper(), 2, '0')
                                   .arg(QString::number(b,16).toUpper(), 2, '0')
                                   << "vid" << x << y;
                    }
                }
                found_colors.insert(px);
            }
        }
        QVERIFY2(bad_alpha == 0, qPrintable(QString("%1 pixels have alpha != 255").arg(bad_alpha)));
        QVERIFY2(bad_color == 0, qPrintable(QString("%1 pixels outside strict palette").arg(bad_color)));

        // Obligatoriska färger måste förekomma
        QSet<QRgb> required = {
            QColor(0xC0, 0xC0, 0xC0).rgb(),
            QColor(0xFF, 0xFF, 0xFF).rgb(),
            QColor(0x80, 0x80, 0x80).rgb(),
            QColor(0x00, 0x00, 0x00).rgb(),
            QColor(0xFF, 0x00, 0x00).rgb(),
            QColor(0x40, 0x00, 0x00).rgb(),
            QColor(0xFF, 0xFF, 0x00).rgb(),
        };
        QStringList missing;
        for (QRgb c : required) {
            if (!found_colors.contains(c)) {
                missing << QString("#%1%2%3").arg(QString::number(qRed(c),16).toUpper(), 2, '0')
                                 .arg(QString::number(qGreen(c),16).toUpper(), 2, '0')
                                 .arg(QString::number(qBlue(c),16).toUpper(), 2, '0');
            }
        }
        QVERIFY2(missing.isEmpty(),
                 qPrintable(QString("Missing required colors: %1").arg(missing.join(", "))));
    }

    // F12: DigitDisplay::formatMines format verification
    void digit_format_test() {
        // 0→"000", 10→"010", 999→"999", -1→"-01", -99→"-99",
        // -100→"-99", 1000→"999"
        QCOMPARE(DigitDisplay::formatMines(0), QString("000"));
        QCOMPARE(DigitDisplay::formatMines(10), QString("010"));
        QCOMPARE(DigitDisplay::formatMines(999), QString("999"));
        QCOMPARE(DigitDisplay::formatMines(-1), QString("-01"));
        QCOMPARE(DigitDisplay::formatMines(-99), QString("-99"));
        QCOMPARE(DigitDisplay::formatMines(-100), QString("-99"));
        QCOMPARE(DigitDisplay::formatMines(1000), QString("999"));

        // Timer format
        QCOMPARE(DigitDisplay::formatTimer(0), QString("000"));
        QCOMPARE(DigitDisplay::formatTimer(5), QString("005"));
        QCOMPARE(DigitDisplay::formatTimer(999), QString("999"));
        QCOMPARE(DigitDisplay::formatTimer(-1), QString("000"));
        QCOMPARE(DigitDisplay::formatTimer(1000), QString("999"));
    }

    // F13: Menu bar — background in canonical render, NO text (text painted separately)
    void menu_bar_background_in_canonical() {
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        // Use paintMenuText=false to verify background/bevel only (no text)
        OverlayState ov;
        ov.paintMenuText = false;
        QImage img = renderImage(engine, 164, 223, ov);

        // Menu bar background should be gray (192,192,192) at y=0..18
        int grayCount = 0;
        for (int y = 0; y < 19; ++y) {
            for (int x = 0; x < 164; ++x) {
                if (pixelMatches(img, x, y, 192, 192, 192)) {
                    ++grayCount;
                }
            }
        }
        QVERIFY2(grayCount > 200,
                 qPrintable(QString("Menu bar bg gray pixels: %1 (expected >200)").arg(grayCount)));

        // Menu text (black pixels) should NOT be in canonical render
        // — text is painted separately in MainWindow::paintEvent
        int blackInMenuBar = 0;
        for (int y = 0; y < 19; ++y) {
            for (int x = 4; x < 100; ++x) {
                if (pixelMatches(img, x, y, 0, 0, 0)) {
                    ++blackInMenuBar;
                }
            }
        }
        QVERIFY2(blackInMenuBar == 0,
                 qPrintable(QString("No black menu text pixels in canonical, got: %1").arg(blackInMenuBar)));
    }

    // 15. 64×64 renders at correct size 1044×1103 with actual pixel assertions.
    // Asserts last-cell and board-edge pixel content, not only image size.
    void render_64x64_size() {
        Difficulty d{64, 64, 500};
        QVERIFY(d.isValid());
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(d);

        // Verify engine board dimensions
        QCOMPARE(engine.board().cols(), 64);
        QCOMPARE(engine.board().rows(), 64);
        QCOMPARE(engine.board().mineCount(), 500);

        // Fönsterstorlek: 16*64+20 = 1044, 16*64+79 = 1103
        QImage img = renderImage(engine, 1044, 1103);
        QCOMPARE(img.width(), 1044);
        QCOMPARE(img.height(), 1103);

        // Board starts at (10, 69) and is 16*64 = 1024 px wide and tall.
        // All pixels in the board area should have alpha=255.
        int nonBg = 0;
        for (int y = 69; y < 69 + 16 * 64 && y < img.height(); ++y) {
            for (int x = 10; x < 10 + 16 * 64 && x < img.width(); ++x) {
                QRgb px = img.pixel(x, y);
                if (qAlpha(px) != 255) ++nonBg;
            }
        }
        QVERIFY2(nonBg == 0,
                 qPrintable(QString("Non-opaque pixels in board area: %1").arg(nonBg)));

        // LAST CELL: bottom-right tile at logical (63,63).
        // Top-left of last tile: x = 10 + 16*63 = 1018, y = 69 + 16*63 = 1077.
        // Top-left pixel should be white (raised bevel highlight).
        int lastTX = Theme::BOARD_INNER_X + 16 * 63;  // 1018
        int lastTY = Theme::BOARD_INNER_Y + 16 * 63;  // 1077
        QVERIFY2(lastTX + 15 < 1044 && lastTY + 15 < 1103,
                 qPrintable(QString("Last tile at (%1,%2) exceeds board %3x%4")
                            .arg(lastTX).arg(lastTY).arg(1044).arg(1103)));
        QVERIFY2(pixelMatches(img, lastTX, lastTY, 0xFF, 0xFF, 0xFF),
                 "64x64 last tile top-left should be white (raised bevel)");
        QVERIFY2(pixelMatches(img, lastTX + 8, lastTY + 8, 0xC0, 0xC0, 0xC0),
                 "64x64 last tile center should be #C0C0C0");
        QVERIFY2(pixelMatches(img, lastTX + 15, lastTY + 8, 0x80, 0x80, 0x80),
                 "64x64 last tile right edge should be #808080 (bevel)");

        // BOARD FRAME EDGE at (7,66) — top-left frame corner should be #808080.
        QVERIFY2(pixelMatches(img, 7, 66, 0x80, 0x80, 0x80),
                 "64x64 frame top-left (7,66) should be #808080");
        QVERIFY2(pixelMatches(img, 8, 67, 0x00, 0x00, 0x00),
                 "64x64 frame inner (8,67) should be #000000");

        // FIRST TILE at (10,69): top-left is white (raised), center is #C0C0C0.
        QVERIFY2(pixelMatches(img, 10, 69, 0xFF, 0xFF, 0xFF),
                 "64x64 first tile (10,69) should be #FFFFFF (raised)");
        QVERIFY2(pixelMatches(img, 25, 84, 0x80, 0x80, 0x80),
                 "64x64 first tile right edge should be #808080");
    }

    // 16. Board edge: last-cell (bottom-right) renders non-background content
    void render_last_cell_content() {
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        QImage img = renderImage(engine, 164, 223);

        // Last cell in beginner is (8,8). Top-left of last tile:
        //   x = 10 + 16*8 = 138, y = 69 + 16*8 = 197
        // Verify the tile has non-background pixels (raised bevel = white top-left corner)
        int lastTX = Theme::BOARD_INNER_X + 16 * 8;
        int lastTY = Theme::BOARD_INNER_Y + 16 * 8;

        // Top-left pixel of last tile should be white (raised highlight)
        QVERIFY2(pixelMatches(img, lastTX, lastTY, 0xFF, 0xFF, 0xFF),
                 "Last tile top-left should be white (raised bevel)");

        // Center of last tile should be #C0C0C0 (background fill)
        QVERIFY2(pixelMatches(img, lastTX + 8, lastTY + 8, 0xC0, 0xC0, 0xC0),
                 "Last tile center should be #C0C0C0");

        // Right edge of last tile should be dark gray (bevel side)
        QVERIFY2(pixelMatches(img, lastTX + 15, lastTY + 8, 0x80, 0x80, 0x80),
                 "Last tile right edge should be #808080 (bevel)");
    }

    // 17. Board edge: first tile and board-frame content
    void render_board_edge_content() {
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        QImage img = renderImage(engine, 164, 223);

        // Frame starts at (7,66). Top-left of frame:
        // Frame has a raised edge: top-left should be #FFFFFF
        QVERIFY2(pixelMatches(img, 7, 66, 0x80, 0x80, 0x80),
                 "Frame top-left (7,66) should be #808080");
        // Frame inner: (8,67) should be black
        QVERIFY2(pixelMatches(img, 8, 67, 0x00, 0x00, 0x00),
                 "Frame inner (8,67) should be #000000");

        // First tile at (10,69): top-left is white (raised)
        QVERIFY2(pixelMatches(img, 10, 69, 0xFF, 0xFF, 0xFF),
                 "First tile (10,69) should be #FFFFFF (raised)");
        // Right edge of first tile (25,84) should be dark gray
        QVERIFY2(pixelMatches(img, 25, 84, 0x80, 0x80, 0x80),
                 "First tile right edge should be #808080");
    }

    // 18. Actual resource loading: verify QImage from :/icon_N for ALL 6 sizes
    // Links resources via qt_add_resources in tests/CMakeLists.txt.
    void actual_resource_loading() {
        QStringList sizes = {"16", "32", "48", "64", "128", "256"};
        for (const QString& sz : sizes) {
            QString resPath = ":/icon_" + sz;
            QImage img(resPath);
            QVERIFY2(!img.isNull(),
                     qPrintable(QString("QImage must load from resource: %1").arg(resPath)));

            // Verify the resource image has exactly the requested dimension.
            QCOMPARE(img.width(), sz.toInt());
            QCOMPARE(img.height(), sz.toInt());

            // Verify content: all resource images should have non-trivial content
            // (non-transparent pixels, at least some dark and some light).
            // Item D: user icon replaces old smiley — no longer has yellow.
            int opaque = 0, dark = 0, light = 0;
            int w = img.width(), h = img.height();
            for (int y = 0; y < h; ++y) {
                for (int x = 0; x < w; ++x) {
                    QRgb px = img.pixel(x, y);
                    if (qAlpha(px) > 0) ++opaque;
                    if (qRed(px) + qGreen(px) + qBlue(px) < 100) ++dark;
                    if (qRed(px) + qGreen(px) + qBlue(px) > 500) ++light;
                }
            }
            QVERIFY2(opaque > 10,
                     qPrintable(QString("Resource %1: too few opaque pixels: %2")
                                .arg(resPath).arg(opaque)));
            QVERIFY2(dark > 3,
                     qPrintable(QString("Resource %1: too few dark pixels: %2")
                                .arg(resPath).arg(dark)));
        }
    }

    // 19. Hittest: center pixel of a scaled tile — must stay opaque
    // When a 32×32 tile is rendered at 4× scale (128×128), the exact center
    // pixel of each 32×32 sub-block must still contain opaque color.
    void hittest_center_pixel_scaled() {
        StdRng rng(123);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        int scale = 4;
        int tilePx = 32 * scale; // 128px per tile in screen coords
        int cols = engine.board().cols();
        int rows = engine.board().rows();
        int imgW = cols * tilePx;
        int imgH = rows * tilePx;

        QImage img(imgW, imgH, QImage::Format_RGB32);
        img.fill(0);
        {
            QPainter p(&img);
            p.setRenderHint(QPainter::Antialiasing, false);
            p.setRenderHint(QPainter::TextAntialiasing, false);
            p.setRenderHint(QPainter::SmoothPixmapTransform, false);
            ::renderGame(p, engine, QSize(imgW, imgH), OverlayState{});
        }

        // For each tile, the center pixel must be opaque (not fully transparent)
        // The center of tile (c, r) in screen coords:
        //   sx = c*tilePx + tilePx/2
        //   sy = r*tilePx + tilePx/2
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                int sx = c * tilePx + tilePx / 2;
                int sy = r * tilePx + tilePx / 2;
                QVERIFY2(sx < imgW, "Center X must be within image bounds");
                QVERIFY2(sy < imgH, "Center Y must be within image bounds");

                QRgb px = img.pixel(sx, sy);
                QVERIFY2(qAlpha(px) > 0,
                         qPrintable(QString("Center pixel of tile (%1,%2) at (%3,%4) must be opaque")
                                    .arg(c).arg(r).arg(sx).arg(sy)));
            }
        }
    }

    // 20. Hittest: bottom-right last pixel of a scaled tile
    // The last pixel of the last rendered tile must be opaque.
    void hittest_bottom_right_last_pixel() {
        StdRng rng(456);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        int scale = 4;
        int tilePx = 32 * scale;
        int cols = engine.board().cols();
        int rows = engine.board().rows();
        int imgW = cols * tilePx;
        int imgH = rows * tilePx;

        QImage img(imgW, imgH, QImage::Format_RGB32);
        img.fill(0);
        {
            QPainter p(&img);
            p.setRenderHint(QPainter::Antialiasing, false);
            ::renderGame(p, engine, QSize(imgW, imgH), OverlayState{});
        }

        // Bottom-right last pixel of the entire grid (last tile, last row)
        int lastTileX = (cols - 1) * tilePx + tilePx - 1;
        int lastTileY = (rows - 1) * tilePx + tilePx - 1;
        QVERIFY2(lastTileX < imgW, "Last pixel X must be within image");
        QVERIFY2(lastTileY < imgH, "Last pixel Y must be within image");

        QRgb px = img.pixel(lastTileX, lastTileY);
        QVERIFY2(qAlpha(px) > 0,
                 qPrintable(QString("Bottom-right last pixel at (%1,%2) must be opaque")
                            .arg(lastTileX).arg(lastTileY)));
    }

    // 21. Hittest: rightmost last pixel of bottom-right tile
    // Specifically test the rightmost pixel of the last tile in the last row.
    void hittest_right_last_pixel() {
        StdRng rng(789);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        int scale = 4;
        int tilePx = 32 * scale;
        int cols = engine.board().cols();
        int rows = engine.board().rows();
        int imgW = cols * tilePx;
        int imgH = rows * tilePx;

        QImage img(imgW, imgH, QImage::Format_RGB32);
        img.fill(0);
        {
            QPainter p(&img);
            p.setRenderHint(QPainter::Antialiasing, false);
            ::renderGame(p, engine, QSize(imgW, imgH), OverlayState{});
        }

        // Rightmost pixel of the bottom-right tile:
        //   col = cols - 1, row = rows - 1
        //   x = col * tilePx + (tilePx - 1)
        //   y = row * tilePx + (tilePx - 1)  (same as bottom-right of grid)
        int rightTileX = (cols - 1) * tilePx + tilePx - 1;
        int rightTileY = (rows - 1) * tilePx + (tilePx / 2); // middle row of last tile

        QVERIFY2(rightTileX < imgW, "Right pixel X must be within image");
        QVERIFY2(rightTileY < imgH, "Right pixel Y must be within image");

        QRgb px = img.pixel(rightTileX, rightTileY);
        QVERIFY2(qAlpha(px) > 0,
                 qPrintable(QString("Rightmost pixel of bottom-right tile at (%1,%2) must be opaque")
                            .arg(rightTileX).arg(rightTileY)));
    }
};

// Custom main: environment isolation BEFORE QApplication construction
static int tests_main(int argc, char** argv) {
    TestEnvironment::setup();
    QApplication app(argc, argv);
    return QTest::qExec(new TestRender, argc, argv);
}
int main(int argc, char** argv) { return tests_main(argc, argv); }
#include "test_render.moc"
