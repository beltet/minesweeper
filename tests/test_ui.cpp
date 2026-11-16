#include <QtTest/QtTest>
#include <QApplication>
#include <QTimer>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QTemporaryDir>
#include <QPixmap>
#include <QImage>

#include "GameEngine.h"
#include "Rng.h"
#include "Difficulty.h"
#include "Settings.h"
#include "MainWindow.h"
#include "Theme.h"

// Hjälphjälp: räkna om (kolumn,rad) → fönsterkoordinat
// Använder samma formel som MainWindow::colRowFromPoint:
//   localX = Theme::BOARD_INNER_X + 16 * col
//   localY = Theme::BOARD_INNER_Y + 16 * row
// Center = +8 i båda axlar
static QPoint tileCenter(int col, int row) {
    return QPoint(Theme::BOARD_INNER_X + 16 * col + 8,
                  Theme::BOARD_INNER_Y + 16 * row + 8);
}

class TestUI : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        // F9: Unik QSettings-katalog per testkörning.
        tempSettingsDir_ = new QTemporaryDir();
        QVERIFY(tempSettingsDir_->isValid());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, tempSettingsDir_->path());
        QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, tempSettingsDir_->path());
    }

    void cleanupTestCase() {
        delete tempSettingsDir_;
    }

    // === Test 1: Vänsterklick öppnar ruta ===
    void left_click_reveals() {
        Settings& settings = Settings::instance();
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        MainWindow win(engine, settings);
        win.show();

        QTest::qWait(50);

        // Vänsterklick på (4,4) — mittpunkten i rutan
        QPoint pt = tileCenter(4, 4);
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, pt);
        QTest::qWait(50);

        QCOMPARE(engine.status(), GameStatus::Playing);
        QVERIFY(engine.board().at(4, 4).state == CellState::Revealed);
    }

    // === Test 2: Högerklick flaggar (3-stegscykel) ===
    void right_click_cycle_flag_question_hidden() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        settings.setAllowQuestionMarks(true);
        StdRng rng(0);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        engine.setAllowQuestionMarks(true);

        MainWindow win(engine, settings);
        win.show();

        QTest::qWait(50);
        QPoint pt = tileCenter(0, 0);

        // 1. Högerklick → Flagged, minesRemaining minskar
        QTest::mouseClick(&win, Qt::RightButton, Qt::NoModifier, pt);
        QTest::qWait(50);

        QCOMPARE(engine.board().at(0, 0).state, CellState::Flagged);
        QCOMPARE(engine.minesRemaining(), 9);

        // 2. Andra högerklick → Question
        QTest::mouseClick(&win, Qt::RightButton, Qt::NoModifier, pt);
        QTest::qWait(50);

        QCOMPARE(engine.board().at(0, 0).state, CellState::Question);

        // 3. Tredje högerklick → Hidden (marksRemaining återställd)
        QTest::mouseClick(&win, Qt::RightButton, Qt::NoModifier, pt);
        QTest::qWait(50);

        QCOMPARE(engine.board().at(0, 0).state, CellState::Hidden);
        QCOMPARE(engine.minesRemaining(), 10);
    }

    // === Test 3: Marks av → cykeln Flagged→Hidden (ingen Question) ===
    void right_click_no_marks() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        settings.setAllowQuestionMarks(false);
        StdRng rng(0);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        engine.setAllowQuestionMarks(false);

        MainWindow win(engine, settings);
        win.show();

        QTest::qWait(50);
        QPoint pt = tileCenter(0, 0);

        // 1. Högerklick → Flagged
        QTest::mouseClick(&win, Qt::RightButton, Qt::NoModifier, pt);
        QTest::qWait(50);

        QCOMPARE(engine.board().at(0, 0).state, CellState::Flagged);
        QCOMPARE(engine.minesRemaining(), 9);

        // 2. Högerklick → Hidden (ingen Question)
        QTest::mouseClick(&win, Qt::RightButton, Qt::NoModifier, pt);
        QTest::qWait(50);

        QCOMPARE(engine.board().at(0, 0).state, CellState::Hidden);
        QCOMPARE(engine.minesRemaining(), 10);
    }

    // === Test 4: Smiley startar nytt spel ===
    void smiley_new_game() {
        Settings& settings = Settings::instance();
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        MainWindow win(engine, settings);
        win.show();

        QTest::qWait(50);

        // Öppna några rutor
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(4, 4));
        QTest::qWait(50);

        int revealedBefore = engine.board().revealedSafeCount();
        QVERIFY(revealedBefore > 0);

        // Klicka på smileyns centrum: Theme::SMILEY_X+13, Theme::SMILEY_Y+13
        QPoint smileyPt(Theme::SMILEY_X + 13, Theme::SMILEY_Y + 13);
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, smileyPt);
        QTest::qWait(50);

        QCOMPARE(engine.status(), GameStatus::Ready);
        QCOMPARE(engine.board().revealedSafeCount(), 0);
    }

    // === Test 5: Chord via mittenknapp ===
    void middle_button_chord() {
        // Använd SeqRng för deterministisk brädekonstruktion där vi kan kontrollera brädet.
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        settings.setAllowQuestionMarks(false);
        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15});
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        engine.setAllowQuestionMarks(false);

        MainWindow win(engine, settings);
        win.show();

        QTest::qWait(50);

        // Öppna en ruta för att starta spelet
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);

        QCOMPARE(engine.status(), GameStatus::Playing);

        // Hitta en Revealed-cell med adjacent > 0
        int chordCol = -1, chordRow = -1;
        const Board& b = engine.board();
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (b.at(c, r).state == CellState::Revealed && b.at(c, r).adjacent > 0) {
                    chordCol = c;
                    chordRow = r;
                    goto found;
                }
            }
        }
        found:;
        QVERIFY2(chordCol >= 0, "No revealed cell with adjacent>0 found");

        // Sparat brädet före chord för jämförelse
        int revealedBefore = engine.board().revealedSafeCount();

        // Flagga grannminor — vi flaggar exakt de minor som finns runt cellen
        auto neighbors = b.neighbors(chordCol, chordRow);
        int minesAround = 0;
        
        for (auto& nb : neighbors) {
            if (b.at(nb.col, nb.row).mine) {
                QTest::mouseClick(&win, Qt::RightButton, Qt::NoModifier,
                                  tileCenter(nb.col, nb.row));
                QTest::qWait(50);
                ++minesAround;
            }
        }

        // Verifiera att vi flaggat exakt rätt antal minor
        QCOMPARE(minesAround, static_cast<int>(b.at(chordCol, chordRow).adjacent));

        // Mittenklick på sifferrutan → chord (via UI)
        QTest::mouseClick(&win, Qt::MiddleButton, Qt::NoModifier,
                          tileCenter(chordCol, chordRow));
        QTest::qWait(50);

        // Minst EN ny ruta ska ha öppnats — inget QSKIP, inget fallback
        int revealedAfter = engine.board().revealedSafeCount();
        QVERIFY2(revealedAfter > revealedBefore,
                 qPrintable(QString("Chord via middle-button opened %1→%2 cells, expected increase")
                            .arg(revealedBefore).arg(revealedAfter)));
    }

    // === Test 6: Timer startar/stannar ===
    void timer_starts_stops() {
        Settings& settings = Settings::instance();
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        MainWindow win(engine, settings);
        win.show();

        QTest::qWait(50);

        // Timer ska vara inaktiv i Ready-läge
        QTimer* gameTimer = win.findChild<QTimer*>("gameTimer");
        QVERIFY(gameTimer);
        QVERIFY(!gameTimer->isActive());

        // Första giltiga öppning → timer startar
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(4, 4));
        QTest::qWait(50);

        QVERIFY(gameTimer->isActive());

        // Förlust: klicka på en mina → timer stoppas
        int mineC = -1, mineR = -1;
        const Board& b = engine.board();
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (b.at(c, r).mine) {
                    mineC = c; mineR = r;
                    goto mine_found;
                }
            }
        }
        mine_found:;

        if (mineC >= 0) {
            QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(mineC, mineR));
            QTest::qWait(50);
        }

        QVERIFY(engine.status() == GameStatus::Lost || engine.status() == GameStatus::Won);
        QVERIFY(!gameTimer->isActive());
    }

    // === Test 7: Fönsterstorlek per svårighetsgrad ===
    void window_size_beginner() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        StdRng rng(42);
        GameEngine engine(rng);

        MainWindow win(engine, settings);
        QCOMPARE(win.size(), QSize(16 * 9 + 20, 16 * 9 + 79));
        QCOMPARE(win.size(), QSize(164, 223));
    }

    void window_size_intermediate() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::intermediate());
        StdRng rng(42);
        GameEngine engine(rng);

        MainWindow win(engine, settings);
        QCOMPARE(win.size(), QSize(16 * 16 + 20, 16 * 16 + 79));
        QCOMPARE(win.size(), QSize(276, 335));
    }

    void window_size_expert() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::expert());
        StdRng rng(42);
        GameEngine engine(rng);

        MainWindow win(engine, settings);
        QCOMPARE(win.size(), QSize(16 * 30 + 20, 16 * 16 + 79));
        QCOMPARE(win.size(), QSize(500, 335));
    }

    // === Test 8: Menyradens höjd — klick ovanför brädet → ingen ruta ===
    void menu_bar_clicks() {
        Settings& settings = Settings::instance();
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        MainWindow win(engine, settings);
        win.show();

        QTest::qWait(50);

        // Klick på (4, 9) — i menyraden (y < 19), ovanför brädet (y < 66)
        // Ska INTE öppna någon ruta
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, QPoint(4, 9));
        QTest::qWait(50);

        // (0,0) ska fortfarande vara Hidden (ej Revealed)
        QCOMPARE(engine.board().at(0, 0).state, CellState::Hidden);

        // Återställ: nytt spel
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier,
                          QPoint(Theme::SMILEY_X + 13, Theme::SMILEY_Y + 13));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Ready);

        // Klick på (10+8, 69+8) = (18, 77) — mittpunkt i ruta (0,0) på brädet
        // Ska öppna ruta (0,0)
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, QPoint(18, 77));
        QTest::qWait(50);

        QCOMPARE(engine.status(), GameStatus::Playing);
        QCOMPARE(engine.board().at(0, 0).state, CellState::Revealed);
    }

    // === Test 9: Settings-validering — ogiltiga värden → fallback till beginner ===
    void settings_invalid_fallback() {
        Settings& settings = Settings::instance();

        // Skriv ogiltiga värden via QSettings.
        QSettings qs(Settings::org(), Settings::app());
        qs.setValue("difficulty/cols", 100000);
        qs.setValue("difficulty/rows", 100000);
        qs.setValue("difficulty/mines", 100000000);

        // Läsa tillbaka → ska returnera EXAKT Difficulty::beginner()
        Difficulty d = settings.difficulty();
        QCOMPARE(d.cols, 9);
        QCOMPARE(d.rows, 9);
        QCOMPARE(d.mines, 10);
        QVERIFY(d.isValid());
        QCOMPARE(settings.difficulty(), Difficulty::beginner());

        // Verifiera att settings-filen korrigerades.
        {
            QSettings qs2(Settings::org(), Settings::app());
            int c = qs2.value("difficulty/cols").toInt();
            QCOMPARE(c, 9);
        }

        // Testa negativa värden.
        qs.setValue("difficulty/cols", -5);
        qs.setValue("difficulty/rows", 9);
        qs.setValue("difficulty/mines", 10);
        {
            QSettings qs3(Settings::org(), Settings::app());
            qs3.beginGroup("difficulty");
            qs3.setValue("cols", -5);
            qs3.setValue("rows", 9);
            qs3.setValue("mines", 10);
            qs3.endGroup();
        }
        // Återställ till giltigt innan nästa test.
        settings.setDifficulty(Difficulty::beginner());
    }

    // === Test 10: Bästa tid — sparas vid vinst ===
    void best_time_saved_on_win() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        engine.reveal(0, 0);

        Board boardSnapshot = engine.board();
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (!boardSnapshot.at(c, r).mine) {
                    engine.reveal(c, r);
                }
            }
        }
        QCOMPARE(engine.status(), GameStatus::Won);

        settings.saveBestTime(9, 9, 10, engine.elapsedSeconds());

        QString t = settings.bestTime(9, 9, 10);
        QVERIFY(!t.isEmpty());
        QVERIFY(t.contains(" s"));
    }

    // === F1: Timer continues after second reveal ===
    void timer_continues_after_second_reveal() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        MainWindow win(engine, settings);
        win.show();
        QTest::qWait(50);

        // Öppna ruta A — startar playing och timer
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Playing);

        QTimer* gameTimer = win.findChild<QTimer*>("gameTimer");
        QVERIFY(gameTimer);
        QVERIFY(gameTimer->isActive());

        // Hitta programmatiskt en cell som är Hidden och !mine
        int c1 = -1, r1 = -1;
        for (int r = 0; r < engine.board().rows() && c1 < 0; ++r)
            for (int c = 0; c < engine.board().cols(); ++c)
                if (!engine.board().at(c, r).mine && engine.board().at(c, r).state == CellState::Hidden) { c1 = c; r1 = r; break; }
        QVERIFY2(c1 >= 0, "No hidden safe cell found");

        // Öppna ruta B — continued Playing, timer ska fortfarande vara aktiv
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(c1, r1));
        QTest::qWait(50);
        QVERIFY(engine.board().at(c1, r1).state == CellState::Revealed);
        QCOMPARE(engine.status(), GameStatus::Playing);
        QVERIFY(gameTimer->isActive());

        // Vänta ~1,3 s och verifiera elapsedSeconds >= 1
        QTest::qWait(1300);
        QVERIFY2(engine.elapsedSeconds() >= 1,
                 qPrintable(QString("elapsed=%1, expected >=1").arg(engine.elapsedSeconds())));

        // Lägg till ett TREDJE klick på en annan dold säker ruta
        int c2 = -1, r2 = -1;
        for (int r = 0; r < engine.board().rows() && c2 < 0; ++r)
            for (int c = 0; c < engine.board().cols(); ++c)
                if (!engine.board().at(c, r).mine && engine.board().at(c, r).state == CellState::Hidden
                    && !(c == c1 && r == r1)) { c2 = c; r2 = r; break; }
        QVERIFY2(c2 >= 0, "No second hidden safe cell found");
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(c2, r2));
        QTest::qWait(50);
        QVERIFY(engine.board().at(c2, r2).state == CellState::Revealed);

        // Vänta ~1,1 s → totalt >2 s — detta ska fånga att klockan nollställs
        QTest::qWait(1100);
        QVERIFY2(engine.elapsedSeconds() >= 2,
                 qPrintable(QString("elapsed=%1, expected >=2").arg(engine.elapsedSeconds())));
    }

    // === F2: UI win saves best time ===
    void ui_win_saves_best_time() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty{9, 9, 12});
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty{9, 9, 12});
        engine.setAllowQuestionMarks(false);

        MainWindow win(engine, settings);
        win.show();
        QTest::qWait(50);

        // Öppna (0,0) för att starta spelet
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Vänta så att timern hinner rulla minst 1 sekund
        QTest::qWait(1500);

        // Öppna ALLA säkra celler — vinst (9x9/12 mines = 69 safe cells)
        const Board& b = engine.board();
        for (int r = 0; r < engine.board().rows(); ++r) {
            for (int c = 0; c < engine.board().cols(); ++c) {
                if (!b.at(c, r).mine) {
                    QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier,
                                      tileCenter(c, r));
                    QTest::qWait(50);
                }
            }
        }

        QCOMPARE(engine.status(), GameStatus::Won);

        QTimer* gameTimer = win.findChild<QTimer*>("gameTimer");
        QVERIFY(gameTimer);
        QVERIFY(!gameTimer->isActive());

        QString t = settings.bestTime(9, 9, 12);
        QVERIFY2(!t.isEmpty(), "Best time should have been saved automatically");
        QVERIFY(t.contains(" s"));

        int seconds = t.section(' ', 0, 0).toInt();
        QVERIFY2(seconds >= 1,
                 qPrintable(QString("Best time seconds=%1, expected >=1").arg(seconds)));
    }

    // === F3: Two-button chord left-first then right-release ===
    void two_button_chord_left_first_then_right_release() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        settings.setAllowQuestionMarks(false);
        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15});
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        engine.setAllowQuestionMarks(false);

        MainWindow win(engine, settings);
        win.show();

        QTest::qWait(50);

        // Öppna (0,0) för att starta spelet
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Hitta en revealed cell med adjacent > 0
        int chordCol = -1, chordRow = -1;
        const Board& b = engine.board();
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (b.at(c, r).state == CellState::Revealed && b.at(c, r).adjacent > 0) {
                    chordCol = c;
                    chordRow = r;
                    goto found;
                }
            }
        }
        found:;
        QVERIFY2(chordCol >= 0, "No revealed cell with adjacent>0 found");

        // Flagga grannminor
        
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (b.at(c, r).mine && b.at(c, r).state == CellState::Hidden) {
                    // Flagga den om den är en granne till chord cellen
                    bool isNeighbor = false;
                    auto nbs = b.neighbors(chordCol, chordRow);
                    for (auto& nb : nbs) {
                        if (nb.col == c && nb.row == r) { isNeighbor = true; break; }
                    }
                    if (isNeighbor) {
                        QTest::mouseClick(&win, Qt::RightButton, Qt::NoModifier,
                                          tileCenter(c, r));
                        QTest::qWait(50);
                    }
                }
            }
        }

        // Spara brädet FÖRE gesten för cell-för-cell-jämförelse
        Board before = engine.board();
        int revealedBefore = engine.board().revealedSafeCount();

        // Utför chord med VÄNSTER-först-släpp:
        QTest::mousePress(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(30);
        QTest::mousePress(&win, Qt::RightButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(30);
        QTest::mouseRelease(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(50);
        QTest::mouseRelease(&win, Qt::RightButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(50);

        int revealedAfter = engine.board().revealedSafeCount();
        QVERIFY2(revealedAfter > revealedBefore,
                 qPrintable(QString("Left-first chord: %1→%2, expected increase")
                            .arg(revealedBefore).arg(revealedAfter)));

        // Cell-för-cell: minst en cell som var Hidden ska nu vara Revealed
        bool foundRevealed = false;
        int cols = engine.board().cols();
        int rows = engine.board().rows();
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                CellState beforeState = before.at(c, r).state;
                CellState afterState = engine.board().at(c, r).state;
                if (beforeState == CellState::Flagged) {
                    QVERIFY2(afterState == CellState::Flagged,
                             qPrintable(QString("Flag at (%1,%2) disappeared").arg(c).arg(r)));
                }
                if (beforeState == CellState::Hidden && afterState == CellState::Revealed) {
                    foundRevealed = true;
                }
            }
        }
        QVERIFY2(foundRevealed, "No Hidden cell became Revealed after chord");

        // Efteråt: ett vanligt högerklick på en dold ruta ska FLAGGA den (fångar stale leftDown)
        // Hitta en dold ruta
        bool foundHidden = false;
        for (int r = 0; r < engine.board().rows(); ++r) {
            for (int c = 0; c < engine.board().cols(); ++c) {
                if (engine.board().at(c, r).state == CellState::Hidden) {
                    foundHidden = true;
                    QTest::mouseClick(&win, Qt::RightButton, Qt::NoModifier,
                                      tileCenter(c, r));
                    QTest::qWait(50);
                    QVERIFY(engine.board().at(c, r).state == CellState::Flagged);
                    goto flagTestDone;
                }
            }
        }
        flagTestDone:;
        QVERIFY2(foundHidden, "No hidden cell for stale-leftDown check");
    }

    // === F4: Two-button chord right-first then left-release ===
    void two_button_chord_right_first_then_left_release() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        settings.setAllowQuestionMarks(false);
        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15});
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        engine.setAllowQuestionMarks(false);

        MainWindow win(engine, settings);
        win.show();

        QTest::qWait(50);

        // Öppna (0,0) för att starta spelet
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Hitta en revealed cell med adjacent > 0
        int chordCol = -1, chordRow = -1;
        const Board& b = engine.board();
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (b.at(c, r).state == CellState::Revealed && b.at(c, r).adjacent > 0) {
                    chordCol = c;
                    chordRow = r;
                    goto found;
                }
            }
        }
        found:;
        QVERIFY2(chordCol >= 0, "No revealed cell with adjacent>0 found");

        // Flagga grannminor
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (b.at(c, r).mine && b.at(c, r).state == CellState::Hidden) {
                    bool isNeighbor = false;
                    auto nbs = b.neighbors(chordCol, chordRow);
                    for (auto& nb : nbs) {
                        if (nb.col == c && nb.row == r) { isNeighbor = true; break; }
                    }
                    if (isNeighbor) {
                        QTest::mouseClick(&win, Qt::RightButton, Qt::NoModifier,
                                          tileCenter(c, r));
                        QTest::qWait(50);
                    }
                }
            }
        }

        // Spara brädet FÖRE gesten för cell-för-cell-jämförelse
        Board before = engine.board();
        int revealedBefore = engine.board().revealedSafeCount();

        // Utför chord med HÖGER-först-släpp:
        QTest::mousePress(&win, Qt::RightButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(30);
        QTest::mousePress(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(30);
        QTest::mouseRelease(&win, Qt::RightButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(50);
        QTest::mouseRelease(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(50);

        int revealedAfter = engine.board().revealedSafeCount();
        QVERIFY2(revealedAfter > revealedBefore,
                 qPrintable(QString("Right-first chord: %1→%2, expected increase")
                            .arg(revealedBefore).arg(revealedAfter)));

        // Cell-för-cell: minst en cell som var Hidden ska nu vara Revealed
        bool foundRevealed = false;
        int cols = engine.board().cols();
        int rows = engine.board().rows();
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                CellState beforeState = before.at(c, r).state;
                CellState afterState = engine.board().at(c, r).state;
                if (beforeState == CellState::Flagged) {
                    QVERIFY2(afterState == CellState::Flagged,
                             qPrintable(QString("Flag at (%1,%2) disappeared").arg(c).arg(r)));
                }
                if (beforeState == CellState::Hidden && afterState == CellState::Revealed) {
                    foundRevealed = true;
                }
            }
        }
        QVERIFY2(foundRevealed, "No Hidden cell became Revealed after chord");

        // Efteråt: ett vanligt högerklick på en dold ruta ska FLAGGA den (fångar stale leftDown)
        // Hitta en dold ruta
        bool foundHidden = false;
        for (int r = 0; r < engine.board().rows(); ++r) {
            for (int c = 0; c < engine.board().cols(); ++c) {
                if (engine.board().at(c, r).state == CellState::Hidden) {
                    foundHidden = true;
                    QTest::mouseClick(&win, Qt::RightButton, Qt::NoModifier,
                                      tileCenter(c, r));
                    QTest::qWait(50);
                    QVERIFY(engine.board().at(c, r).state == CellState::Flagged);
                    goto flagTestDone;
                }
            }
        }
        flagTestDone:;
        QVERIFY2(foundHidden, "No hidden cell for stale-leftDown check");
    }

    // === F5: Middle chord requires press ===
    void middle_chord_requires_press() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        settings.setAllowQuestionMarks(false);
        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15});
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        engine.setAllowQuestionMarks(false);

        MainWindow win(engine, settings);
        win.show();

        QTest::qWait(50);

        // Öppna (0,0)
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);

        // Hitta en revealed cell med adjacent > 0
        int chordCol = -1, chordRow = -1;
        const Board& b = engine.board();
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (b.at(c, r).state == CellState::Revealed && b.at(c, r).adjacent > 0) {
                    chordCol = c;
                    chordRow = r;
                    goto found;
                }
            }
        }
        found:;
        QVERIFY2(chordCol >= 0, "No revealed cell with adjacent>0 found");

        // Flagga grannminor
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (b.at(c, r).mine && b.at(c, r).state == CellState::Hidden) {
                    bool isNeighbor = false;
                    auto nbs = b.neighbors(chordCol, chordRow);
                    for (auto& nb : nbs) {
                        if (nb.col == c && nb.row == r) { isNeighbor = true; break; }
                    }
                    if (isNeighbor) {
                        QTest::mouseClick(&win, Qt::RightButton, Qt::NoModifier,
                                          tileCenter(c, r));
                        QTest::qWait(50);
                    }
                }
            }
        }

        // Negativ kontroll: release UTAN föregående press → brädet oförändrat
        // (grannminor är flaggade så chordet bevisligen skulle öppna rutor)
        int revealedBefore = engine.board().revealedSafeCount();
        QTest::mouseRelease(&win, Qt::MiddleButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(50);
        QCOMPARE(engine.board().revealedSafeCount(), revealedBefore);

        // Positiv kontroll: press + release → ska chorda
        QTest::mousePress(&win, Qt::MiddleButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(30);
        QTest::mouseRelease(&win, Qt::MiddleButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(50);

        int revealedAfter = engine.board().revealedSafeCount();
        QVERIFY2(revealedAfter > revealedBefore,
                 qPrintable(QString("Press+release chord: %1→%2, expected increase")
                            .arg(revealedBefore).arg(revealedAfter)));
    }

    // === F6: Cancelled click restores board ===
    void cancelled_click_restores_board() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        MainWindow win(engine, settings);
        win.show();
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Ready);

        const int c = 0, r = 0;
        QVERIFY(engine.board().at(c, r).state == CellState::Hidden);

        QPixmap fresh = win.grab();

        // Press på dold ruta → synlig nedtryckt preview
        QTest::mousePress(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(c, r));
        QTest::qWait(30);
        QImage pressed = win.grab().toImage();
        QImage freshImg = fresh.toImage();
        int diff = 0;
        for (int y = Theme::BOARD_INNER_Y; y < Theme::BOARD_INNER_Y + 16; ++y)
            for (int x = Theme::BOARD_INNER_X; x < Theme::BOARD_INNER_X + 16; ++x)
                if (pressed.pixel(x, y) != freshImg.pixel(x, y)) ++diff;
        QVERIFY2(diff > 0, "Pressed preview not visible");

        // Släpp utanför brädet → exakt återställning
        QTest::mouseRelease(&win, Qt::LeftButton, Qt::NoModifier, QPoint(2, 120));
        QTest::qWait(50);
        QVERIFY(!engine.isFacePressed());
        QCOMPARE(engine.status(), GameStatus::Ready);
        QVERIFY(engine.board().at(c, r).state == CellState::Hidden);

        QImage after = win.grab().toImage();
        for (int y = 0; y < after.height(); ++y)
            for (int x = 0; x < after.width(); ++x)
                QVERIFY2(after.pixel(x, y) == freshImg.pixel(x, y),
                         qPrintable(QString("Widget differs at %1,%2").arg(x).arg(y)));
    }

    // === F7: Menu game click shows popup ===
    void menu_game_click_shows_popup() {
        Settings& settings = Settings::instance();
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        MainWindow win(engine, settings);
        win.show();

        QTest::qWait(50);

        // Klicka i Game-rektangeln (x=4, y=9 — i menyraden)
        QFontMetrics fm(Theme::menuFont());
        Theme::MenuRects rects = Theme::calcMenuRects(fm);
        QPoint gamePos = rects.game.center();
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, gamePos);
        QTest::qWait(50);

        QVERIFY(win.gameMenu_->isVisible());

        // Stäng menyn direkt
        win.gameMenu_->close();
        QTest::qWait(50);
        QVERIFY(!win.gameMenu_->isVisible());

        // Klicka i Help-rektangeln
        QPoint helpPos = rects.help.center();
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, helpPos);
        QTest::qWait(50);

        QVERIFY(win.helpMenu_->isVisible());

        // Stäng menyn direkt
        win.helpMenu_->close();
        QTest::qWait(50);
        QVERIFY(!win.helpMenu_->isVisible());

        // Klicka mellan Game och Help — ingen meny ska öppnas
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier,
                          QPoint(rects.game.right() + 4, 9));
        QTest::qWait(100);
        QVERIFY(!win.gameMenu_->isVisible());
        QVERIFY(!win.helpMenu_->isVisible());

        // Klicka långt till höger i menyraden → ingen meny, brädet oförändrat
        Board boardBefore = engine.board();
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, QPoint(100, 9));
        QTest::qWait(100);
        QVERIFY(!win.gameMenu_->isVisible());
        QVERIFY(!win.helpMenu_->isVisible());
        QCOMPARE(engine.status(), GameStatus::Ready);
        for (int r = 0; r < boardBefore.rows(); ++r)
            for (int c = 0; c < boardBefore.cols(); ++c) {
                QCOMPARE(engine.board().at(c, r).state, boardBefore.at(c, r).state);
                QCOMPARE(engine.board().at(c, r).mine, boardBefore.at(c, r).mine);
            }
    }

    // === F8: Settings invalid fallback strict ===
    void settings_invalid_fallback_strict() {
        Settings& settings = Settings::instance();

        // Skriv korrupta värden
        QSettings qs(Settings::org(), Settings::app());
        qs.setValue("difficulty/cols", 100000);
        qs.setValue("difficulty/rows", 100000);
        qs.setValue("difficulty/mines", 100000000);

        // Läs tillbaka — ska returna EXAKT Difficulty::beginner()
        Difficulty d = settings.difficulty();
        QCOMPARE(d, Difficulty::beginner());
        QVERIFY(d.isValid());

        // Testa negativa dimensioner
        qs.setValue("difficulty/cols", -5);
        qs.setValue("difficulty/rows", 9);
        qs.setValue("difficulty/mines", 10);
        {
            QSettings qs2(Settings::org(), Settings::app());
            Difficulty d2 = Settings::instance().difficulty();
            QCOMPARE(d2, Difficulty::beginner());
        }
    }
private:
    QTemporaryDir* tempSettingsDir_ = nullptr;
};

QTEST_MAIN(TestUI)
#include "test_ui.moc"
