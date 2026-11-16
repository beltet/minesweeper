#include "GameRenderer.h"
#include "TilePainter.h"
#include "DigitDisplay.h"
#include "SmileyButton.h"
#include "Bevel.h"
#include <QFont>
#include <QApplication>
#include <QCursor>

void renderGame(QPainter& p, const GameEngine& engine, QSize size,
                const OverlayState& ov)
{
    // --- Render hints (must match MainWindow::paintEvent) ---
    p.setRenderHint(QPainter::Antialiasing, false);
    p.setRenderHint(QPainter::TextAntialiasing, false);
    p.setRenderHint(QPainter::SmoothPixmapTransform, false);

    int cols = engine.board().cols();
    int rows = engine.board().rows();
    int cw = size.width();
    int ch = size.height();
    GameStatus status = engine.status();

    // === Bakgrund ===
    p.fillRect(0, 0, cw, ch, Theme::COLOR_BACKGROUND);

    // === Menyrad (19 px, klassisk Win95-stil) ===
    p.fillRect(0, 0, cw, 19, Theme::COLOR_BACKGROUND);

    // Menytext: pixelSize 11, ej fet, svart penna.
    // QFont::NoAntialias krävs — TextAntialiasing=false räcker inte;
    // Qt blandar fortfarande underpixlar utan style-strategin.
    QFont menuFont("Sans");
    menuFont.setPixelSize(11);
    menuFont.setBold(false);
    menuFont.setStyleStrategy(QFont::NoAntialias);
    p.setFont(menuFont);
    p.setPen(Qt::black);

    // "Game" — vänstermarginal 4 px, centrerat vertikalt
    {
        QString text = "Game";
        int x = 4;
        QRect mr(x, 0, p.fontMetrics().horizontalAdvance(text), 19);
        p.drawText(mr, Qt::AlignLeft | Qt::AlignVCenter, text);

        // Upphöjd kant om menyn är öppen
        if (ov.openMenu == 0) {
            p.setPen(Theme::COLOR_LIGHT);
            p.drawLine(mr.left(), mr.top(), mr.right(), mr.top());
            p.drawLine(mr.left(), mr.top(), mr.left(), mr.bottom());
            p.setPen(Theme::COLOR_DARK);
            p.drawLine(mr.left(), mr.bottom(), mr.right(), mr.bottom());
            p.drawLine(mr.right(), mr.top(), mr.right(), mr.bottom());
        }
        p.setPen(Qt::black);
    }

    // "Help" — 16 px mellanrum efter "Game"
    {
        QString text = "Help";
        int gameW = p.fontMetrics().horizontalAdvance("Game");
        int x = 4 + gameW + 16;
        QRect mr(x, 0, p.fontMetrics().horizontalAdvance(text), 19);
        p.drawText(mr, Qt::AlignLeft | Qt::AlignVCenter, text);

        // Upphöjd kant om menyn är öppen
        if (ov.openMenu == 1) {
            p.setPen(Theme::COLOR_LIGHT);
            p.drawLine(mr.left(), mr.top(), mr.right(), mr.top());
            p.drawLine(mr.left(), mr.top(), mr.left(), mr.bottom());
            p.setPen(Theme::COLOR_DARK);
            p.drawLine(mr.left(), mr.bottom(), mr.right(), mr.bottom());
            p.drawLine(mr.right(), mr.top(), mr.right(), mr.bottom());
        }
        p.setPen(Qt::black);
    }

    // === Toppanel — dynamisk layout ===
    Theme::TopPanelLayout layout = Theme::calcTopPanelLayout(cw);

    int topBarX = Theme::TOPBAR_X;
    int topBarY = Theme::TOPBAR_Y;
    int topBarW = cw - 2 * Theme::MARGIN_LEFT;
    Bevel::drawSunken(p, QRect(topBarX, topBarY, topBarW, Theme::TOPBAR_H), 2);

    // Minräknare
    QString minesText = DigitDisplay::formatMines(engine.minesRemaining());
    DigitDisplay::drawDisplay(p, layout.minesDisplayX, Theme::DISPLAY_Y,
                              Theme::DISPLAY_W, Theme::DISPLAY_H, minesText);

    // Smiley
    SmileyFace face;
    switch (status) {
        case GameStatus::Won:    face = SmileyFace::Win;     break;
        case GameStatus::Lost:   face = SmileyFace::Dead;    break;
        default:
            // Förvånad ansikte: endast vid chord-gest (båda knappar nere på brädet)
            // Inte vid ren smiley-tryck.
            if (ov.facePressed && ov.pressedCol >= 0 && ov.pressedRow >= 0)
                face = SmileyFace::Surprised;
            else
                face = SmileyFace::Smile;
    }
    SmileyButton::drawButton(p,
        QRect(layout.smileyX, Theme::SMILEY_Y, Theme::SMILEY_SIZE, Theme::SMILEY_SIZE),
        face, ov.smileyPressed);

    // Timer
    QString timerText = DigitDisplay::formatTimer(engine.elapsedSeconds());
    DigitDisplay::drawDisplay(p, layout.timerDisplayX, Theme::DISPLAY_Y,
                              Theme::DISPLAY_W, Theme::DISPLAY_H, timerText);

    // === Spelfältsram ===
    int frameX = Theme::BOARD_FRAME_X;
    int frameY = Theme::BOARD_FRAME_Y;
    int frameW = 16 * cols + 6;
    int frameH = 16 * rows + 6;
    Bevel::drawBoardFrame(p, QRect(frameX, frameY, frameW, frameH));

    // === Rutor ===
    int bx = Theme::BOARD_INNER_X;
    int by = Theme::BOARD_INNER_Y;
    const Board& board = engine.board();

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            int tx = bx + 16 * col;
            int ty = by + 16 * row;
            const Cell& cell = board.at(col, row);

            bool inChordPreview = false;
            for (auto& cp : ov.chordPreview) {
                if (cp.col == col && cp.row == row) {
                    inChordPreview = true;
                    break;
                }
            }

            // --- LOST: felplacerad flagga → stängd ruta + flagga + rött kryss ---
            if (status == GameStatus::Lost && cell.state == CellState::Flagged) {
                if (cell.mine && !cell.exploded) {
                    // Korrekt flaggad mina — stängd ruta + flagga + rött kryss
                    TilePainter::drawClosedTile(p, tx, ty);
                    TilePainter::drawFlag(p, tx, ty);
                    TilePainter::drawWrongFlag(p, tx, ty);
                } else {
                    // Felplacerad flagga (ingen mina) — stängd ruta + flagga + rött kryss
                    TilePainter::drawClosedTile(p, tx, ty);
                    TilePainter::drawFlag(p, tx, ty);
                    TilePainter::drawWrongFlag(p, tx, ty);
                }
                continue;
            }

            // --- LOST: alla minor visar nu mina (Task 4) ---
            if (cell.state == CellState::Revealed) {
                if (cell.mine) {
                    // Öppna rutan
                    TilePainter::drawOpenTile(p, tx, ty);
                    if (cell.exploded) {
                        // Röd bakgrund för den aktiva minan
                        p.fillRect(tx + 1, ty + 1, 14, 14, Theme::COLOR_RED);
                        // Svart mina över röd
                        TilePainter::drawMine(p, tx, ty, false);  // exploded=false → svart kropp
                    } else {
                        // Vanlig upptäckt mina — svart kropp, taggar, vit glans
                        TilePainter::drawMine(p, tx, ty, false);
                    }
                } else {
                    TilePainter::drawOpenTile(p, tx, ty);
                    if (cell.adjacent > 0) {
                        TilePainter::drawDigit(p, tx, ty, cell.adjacent);
                    }
                }
            } else if (cell.state == CellState::Flagged) {
                TilePainter::drawClosedTile(p, tx, ty);
                TilePainter::drawFlag(p, tx, ty);
            } else if (cell.state == CellState::Question) {
                TilePainter::drawClosedTile(p, tx, ty);
                TilePainter::drawQuestion(p, tx, ty);
            } else if (inChordPreview) {
                TilePainter::drawPressedTile(p, tx, ty);
            } else if (ov.pressedCol == col && ov.pressedRow == row &&
                       cell.state == CellState::Hidden) {
                // Nedtryckt ruta: plan (ingen vit/vänsterkant)
                TilePainter::drawPressedTile(p, tx, ty);
            } else {
                TilePainter::drawClosedTile(p, tx, ty);
            }
        }
    }

    // === Tangentbordsfokus ===
    if (ov.focusCol >= 0 && ov.focusRow >= 0 &&
        status != GameStatus::Won && status != GameStatus::Lost) {
        int fx = bx + 16 * ov.focusCol;
        int fy = by + 16 * ov.focusRow;
        p.setPen(QPen(Qt::black, 1, Qt::DotLine));
        p.drawRect(fx + 1, fy + 1, 14, 14);
    }
}
