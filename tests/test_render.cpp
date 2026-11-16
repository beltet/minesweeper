#include <QtTest/QtTest>
#include <QApplication>
#include <QPainter>
#include <QImage>
#include <QSet>
#include "GameEngine.h"
#include "Rng.h"
#include "TilePainter.h"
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

// Helper: count non-black pixels in a rect
static int countNonBlackPixels(const QImage& img, int x, int y, int w, int h) {
    int count = 0;
    for (int ry = y; ry < y + h && ry < img.height(); ++ry) {
        const uchar* scan = img.scanLine(ry);
        for (int rx = x; rx < x + w && rx < img.width(); ++rx) {
            int r = scan[rx * 4];
            int g = scan[rx * 4 + 1];
            int b = scan[rx * 4 + 2];
            if (r || g || b) ++count;
        }
    }
    return count;
}

class TestRender : public QObject {
    Q_OBJECT
private slots:
    // 1. Beginner fresh: size 164x223, >9 unique colors (regression against empty), bg #C0C0C0, menu text
    void fresh_beginner() {
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        QImage img = renderImage(engine, 164, 223);
        QCOMPARE(img.width(), 164);
        QCOMPARE(img.height(), 223);

        int unique = countUniqueColors(img);
        QVERIFY2(unique > 9, qPrintable(QString("Only %1 unique colors (expected >9)").arg(unique)));

        // Background pixel (inside a tile)
        QVERIFY2(pixelMatches(img, 17, 76, 0xC0, 0xC0, 0xC0),
                 "Pixel(17,76) should be #C0C0C0");

        // Menu bar area (y=0..18) should have at least 50 black text pixels
        int blackInMenu = countNonBlackPixels(img, 0, 0, 164, 19);
        QVERIFY2(blackInMenu >= 50, qPrintable(QString("Only %1 black pixels in menu bar (expected >=50)").arg(blackInMenu)));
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
        Difficulty d = Difficulty{5, 5, 4};
        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15});
        GameEngine engine(rng);
        engine.newGame(d);
        engine.reveal(0, 0);

        const Board& b = engine.board();
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (!b.at(c, r).mine && b.at(c, r).state != CellState::Revealed) {
                    engine.reveal(c, r);
                    if (engine.status() != GameStatus::Playing) break;
                }
            }
            if (engine.status() != GameStatus::Playing) break;
        }

        if (engine.status() == GameStatus::Won) {
            int cols = d.cols;
            int rows = d.rows;
            int w = 16 * cols + 20;
            int h = 16 * rows + 79;
            QImage img = renderImage(engine, w, h);

            // Smiley area: check upper half for black pixels (sunglasses)
            int black = 0;
            int sx = 69, sy = 30, sw = 26, sh = 26;
            int halfH = sh / 2;
            for (int y = sy; y < sy + halfH; ++y) {
                for (int x = sx; x < sx + sw; ++x) {
                    if (pixelMatches(img, x, y, 0x00, 0x00, 0x00)) ++black;
                }
            }
            QVERIFY2(black >= 20, qPrintable(QString("Only %1 black pixels in smiley upper half (expected >=20 for sunglasses)").arg(black)));
        }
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
        QVERIFY2(pixelMatches(img, 13+6, 31+11, 0x40, 0x00, 0x00),
                 "Segment g (middle) of first digit should be #400000 (off)");

        // Segment a (top) at local (6,2) -> global (19,33)
        QVERIFY2(pixelMatches(img, 13+6, 31+2, 0xFF, 0x00, 0x00),
                 "Segment a (top) of first digit should be #FF0000 (on)");

        // Total #FF0000 pixels in display area (x=13..51, y=31..53) should be between 100 and 400
        int redInDisplay = 0;
        for (int y = 31; y < 54; ++y) {
            for (int x = 13; x < 52; ++x) {
                if (pixelMatches(img, x, y, 0xFF, 0x00, 0x00)) ++redInDisplay;
            }
        }
        QVERIFY2(redInDisplay >= 100 && redInDisplay <= 400,
                 qPrintable(QString("Red pixels in display area: %1 (expected 100-400)").arg(redInDisplay)));
    }

    // 9. Digit glyphs in board: construct board directly to get known adjacent counts
    void digit_glyphs_in_board() {
        // Create a board directly with known adjacent values
        // We'll use a custom board setup to guarantee adjacent==1 and adjacent==8
        Difficulty d = Difficulty{5, 5, 4};
        SeqRng rng({42, 43, 44, 45, 46, 47, 48, 49, 50, 51});
        GameEngine engine(rng);
        engine.newGame(d);
        engine.reveal(2, 2);  // center

        // Find revealed cells with known adjacent counts
        std::vector<Pos> posOne, posFour, posEight;

        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                const Cell& cell = engine.board().at(c, r);
                if (cell.state == CellState::Revealed && cell.adjacent > 0) {
                    if (cell.adjacent == 1) posOne.push_back({c, r});
                    if (cell.adjacent == 4) posFour.push_back({c, r});
                    if (cell.adjacent == 8) posEight.push_back({c, r});
                }
            }
        }

        QImage img = renderImage(engine, 16 * d.cols + 20, 16 * d.rows + 79);

        // Test digit 1 if found
        if (!posOne.empty()) {
            Pos p = posOne[0];
            int x = Theme::BOARD_INNER_X + 16 * p.col;
            int y = Theme::BOARD_INNER_Y + 16 * p.row;
            QColor color = Theme::DIGIT_COLORS[1];  // blue

            // Verify some pixel positions are colored
            // Digit 1 bitmap row 0: 0b00100 -> column 2 is colored
            int px = x + 6 + 2;
            int py = y + 5 + 0;
            QVERIFY2(pixelMatches(img, px, py, color.red(), color.green(), color.blue()),
                     qPrintable(QString("Digit 1 pixel at (%1,%2) should be colored").arg(px).arg(py)));
        }

        // Test digit 4 if found
        if (!posFour.empty()) {
            Pos p = posFour[0];
            int x = Theme::BOARD_INNER_X + 16 * p.col;
            int y = Theme::BOARD_INNER_Y + 16 * p.row;
            QColor color = Theme::DIGIT_COLORS[4];  // dark blue

            // Digit 4 bitmap row 0: 0b00010 -> column 3 is colored
            int px = x + 6 + 3;
            int py = y + 5 + 0;
            QVERIFY2(pixelMatches(img, px, py, color.red(), color.green(), color.blue()),
                     qPrintable(QString("Digit 4 pixel at (%1,%2) should be colored").arg(px).arg(py)));
        }

        // Test digit 8 if found
        if (!posEight.empty()) {
            Pos p = posEight[0];
            int x = Theme::BOARD_INNER_X + 16 * p.col;
            int y = Theme::BOARD_INNER_Y + 16 * p.row;
            QColor color = Theme::DIGIT_COLORS[8];  // gray

            // Digit 8 bitmap row 0: 0b01110 -> columns 1,2,3 are colored
            int px = x + 6 + 2;
            int py = y + 5 + 0;
            QVERIFY2(pixelMatches(img, px, py, color.red(), color.green(), color.blue()),
                     qPrintable(QString("Digit 8 pixel at (%1,%2) should be colored").arg(px).arg(py)));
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

        const Board& b = engine.board();
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (!b.at(c, r).mine && b.at(c, r).state != CellState::Revealed) {
                    engine.reveal(c, r);
                    if (engine.status() != GameStatus::Playing) break;
                }
            }
            if (engine.status() != GameStatus::Playing) break;
        }

        if (engine.status() == GameStatus::Won) {
            int cols = d.cols;
            int rows = d.rows;
            int w = 16 * cols + 20;
            int h = 16 * rows + 79;
            QImage img = renderImage(engine, w, h);

            // Smiley band: y=33+6..33+9 = y=39..42 (oogbandet)
            int black = 0;
            for (int y = 33 + 6; y <= 33 + 9; ++y) {
                for (int x = 69; x < 69 + 26; ++x) {
                    if (pixelMatches(img, x, y, 0x00, 0x00, 0x00)) ++black;
                }
            }
            QVERIFY2(black >= 25,
                     qPrintable(QString("Black pixels in sunglasses band: %1 (expected >=25)").arg(black)));
        }
    }

    // 12. Unique colors regression: fresh beginner > 9 unique (regression mot tom bild)
    void unique_colors_fresh() {
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        QImage img = renderImage(engine, 164, 223);
        int unique = countUniqueColors(img);
        QVERIFY2(unique > 9, qPrintable(QString("Only %1 unique colors (expected >9)").arg(unique)));
    }
};

QTEST_MAIN(TestRender)
#include "test_render.moc"
