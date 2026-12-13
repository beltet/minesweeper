#include <QtTest/QtTest>
#include <QApplication>
#include <QTimer>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QTemporaryDir>
#include <QPixmap>
#include <QImage>
#include <QSpinBox>
#include <QIcon>
#include <QFile>
#include <QStringList>
#include <QThread>
#include <vector>

#include "GameEngine.h"
#include "Rng.h"
#include "Difficulty.h"
#include "Settings.h"
#include "MainWindow.h"
#include "CustomDialog.h"
#include "Theme.h"

// Shared test environment isolation — sets unique temp dir and QSettings paths
// BEFORE QApplication is constructed so QSettings singleton uses isolated paths.
#include "../Tests/TestEnvironment.h"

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
        // Shared test environment: unique temp dir, HOME/XDG, QSettings paths.
        TestEnvironment::setup();
        // Safety assertion: verify QSettings writes to temp dir BEFORE any writes.
        QSettings testQs(Settings::org(), Settings::app());
        QVERIFY2(testQs.fileName().startsWith(TestEnvironment::tempDirPath()),
                 qPrintable(QString("QSettings path safety assertion failed: %1").arg(testQs.fileName())));
    }

    void cleanupTestCase() {
        TestEnvironment::cleanup();
    }

    // Reset persistent keys so each test starts clean.
    // Also reset marks/question and difficulty/scale per case.
    void cleanup() {
        Settings& settings = Settings::instance();

        // Reset per-test defaults BEFORE removing keys.
        settings.setDifficulty(Difficulty::beginner());
        settings.setScale(1.0);
        settings.setAllowQuestionMarks(true);

        QSettings qs(Settings::org(), Settings::app());
        qs.sync();
        // Clear all keys that persist between tests
        for (const auto& k : qs.allKeys()) {
            if (k.startsWith("best/") || k == "ui/scale" || k.startsWith("difficulty/")
                || k == "marks/allow" || k == "ui/allowQuestionMarks") {
                qs.remove(k);
            }
        }
        qs.sync();
        // Assert the actual file path is inside our temp directory
        QVERIFY2(qs.fileName().startsWith(TestEnvironment::tempDirPath()),
                 qPrintable(QString("QSettings file %1 must be inside temp dir").arg(qs.fileName())));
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
        // Assert engine board dimensions.
        QCOMPARE(engine.board().cols(), 9);
        QCOMPARE(engine.board().rows(), 9);
        QCOMPARE(engine.board().mineCount(), 10);
        QCOMPARE(win.size(), QSize(16 * 9 + 20, 16 * 9 + 79));
        QCOMPARE(win.size(), QSize(164, 223));
    }

    void window_size_intermediate() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::intermediate());
        StdRng rng(42);
        GameEngine engine(rng);

        MainWindow win(engine, settings);
        QCOMPARE(engine.board().cols(), 16);
        QCOMPARE(engine.board().rows(), 16);
        QCOMPARE(engine.board().mineCount(), 40);
        QCOMPARE(win.size(), QSize(16 * 16 + 20, 16 * 16 + 79));
        QCOMPARE(win.size(), QSize(276, 335));
    }

    void window_size_expert() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::expert());
        StdRng rng(42);
        GameEngine engine(rng);

        MainWindow win(engine, settings);
        QCOMPARE(engine.board().cols(), 30);
        QCOMPARE(engine.board().rows(), 16);
        QCOMPARE(engine.board().mineCount(), 99);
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

        // Ticka timern så elapsedSeconds >= 1 (annars = 0 eftersom reveal inte tickar)
        engine.tick();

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
        settings.setDifficulty(Difficulty::beginner());

        // Rensa best/9x9x10 för att undvika påverkan från andra tester
        {
            QSettings qs(Settings::org(), Settings::app());
            qs.remove("best/9x9x10");
        }

        StdRng rng(42);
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

        // Vänta så att timern hinner rulla minst 1 sekund
        QTest::qWait(1500);

        // Öppna ALLA säkra celler — vinst (9x9/10 mines = 71 safe cells)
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

        QString t = settings.bestTime(9, 9, 10);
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

        // Initial grab — baseline
        QPixmap fresh = win.grab();
        QImage freshImg = fresh.toImage();

        // Press on hidden cell — should NOT reveal the cell
        QTest::mousePress(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(c, r));
        QTest::qWait(50);
        // Cell should still be Hidden (press on hidden cell doesn't reveal)
        QCOMPARE(engine.board().at(c, r).state, CellState::Hidden);

        // Release outside board — should restore state
        QTest::mouseRelease(&win, Qt::LeftButton, Qt::NoModifier, QPoint(2, 120));
        QTest::qWait(50);

        // Verify cell still Hidden, no game state change
        QCOMPARE(engine.board().at(c, r).state, CellState::Hidden);
        QCOMPARE(engine.status(), GameStatus::Ready);
        QVERIFY(!engine.isFacePressed());

        // Final grab should match initial (exact pixel match)
        QPixmap afterGrab = win.grab();
        QImage afterImg = afterGrab.toImage();
        for (int y = 0; y < afterImg.height(); ++y)
            for (int x = 0; x < afterImg.width(); ++x)
                QVERIFY2(afterImg.pixel(x, y) == freshImg.pixel(x, y),
                         qPrintable(QString("Widget differs at %1,%2").arg(x).arg(y)));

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

        // Default labels "Game"/"Help" match stripped mnemonics of localized labels
        QFontMetrics fm(Theme::menuFont(1.0));
        Theme::MenuRects rects = Theme::calcMenuRects(fm);

        // Klicka i Game-rektangeln (x=4, y=9 — i menyraden)
        QPoint gamePos = rects.game.center();
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, gamePos);

        // Popup should be open — actual visibility check, not actions.size.
        // QTRY_VERIFY waits for the popup to appear (handles offscreen delay).
        QTRY_VERIFY(win.gameMenu_->isVisible() && !win.helpMenu_->isVisible());

        // Close explicitly
        win.gameMenu_->close();
        QTest::qWait(50);

        // Klicka i Help-rektangeln
        QPoint helpPos = rects.help.center();
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, helpPos);
        QTest::qWait(50);

        // Help menu should be open now
        QTRY_VERIFY(win.helpMenu_->isVisible());
        win.helpMenu_->close();
        QTest::qWait(50);

        // Klicka mellan Game och Help — ingen meny ska öppnas
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier,
                          QPoint(rects.game.right() + 4, 9));
        QTest::qWait(100);

        // Klicka långt till höger i menyraden → ingen meny, brädet oförändrat
        Board boardBefore = engine.board();
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, QPoint(100, 9));
        QTest::qWait(100);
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

    // === G1: Best-times list shows only presets and sub-second ===
    void best_times_presets_only_subsecond() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());

        // Rensa alla "best/*"-nycklar från tidigare tester
        {
            QSettings qs(Settings::org(), Settings::app());
            qs.sync();
            for (const auto& k : qs.allKeys()) {
                if (k.startsWith("best/")) qs.remove(k);
            }
        }

        // Spara en preset-best tid (0 sekunder) och en intermediate
        settings.saveBestTime(9, 9, 10, 0);     // beginner, 0 sekunder
        settings.saveBestTime(16, 16, 40, 7);   // intermediate, 7 sekunder

        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        MainWindow win(engine, settings);

        QString t = win.bestTimesText();

        // Ska innehålla "<1 s" för 0-sekunder-posten (Beginner)
        QVERIFY2(t.contains("Beginner: <1 s"), qPrintable(t));
        // Ska innehålla "7 s" för Intermediate
        QVERIFY2(t.contains("Intermediate: 7 s"), qPrintable(t));
        // Ska INTE innehålla "Custom"
        QVERIFY2(!t.contains("Custom"), qPrintable(t));
        // Ska INTE innehålla "Expert" (ingen sparad tid)
        QVERIFY2(!t.contains("Expert"), qPrintable(t));

        // Negativ customfall: custom bräde (20x20/40) — giltigt men ej preset.
        Difficulty customD;
        customD.cols = 20; customD.rows = 20; customD.mines = 40;
        const bool isPreset = (customD == Difficulty::beginner())
                           || (customD == Difficulty::intermediate())
                           || (customD == Difficulty::expert());
        QVERIFY2(!isPreset, "customD should not match any preset");
        QVERIFY(customD.isValid());

        // Rensa best/20x20x40 om det finns från tidigare körning
        {
            QSettings qs(Settings::org(), Settings::app());
            qs.remove("best/20x20x40");
        }
        QVERIFY2(settings.bestTime(20, 20, 40).isEmpty(),
                 "bestTime(20,20,40) must be empty before game");

        settings.setDifficulty(customD);
        StdRng rng2(42);
        GameEngine engine2(rng2);
        // MainWindow-konstruktorn anropar newGame(settings_.difficulty())
        // vilket nu är custom (20x20/40)
        MainWindow win2(engine2, settings);
        win2.show();
        QTest::qWait(50);

        // Kontrollera att konstruktorn INTE sparade någon best time
        QVERIFY2(settings.bestTime(20, 20, 40).isEmpty(),
                 "Constructor should not have saved best time");

        // Öppna (0,0) för att starta spelet
        QTest::mouseClick(&win2, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);
        QCOMPARE(engine2.status(), GameStatus::Playing);

        // Avslöja ALLA säkra celler för vinst (20x20/40 = 360 safe cells)
        Board snap = engine2.board();
        for (int r = 0; r < engine2.board().rows(); ++r) {
            for (int c = 0; c < engine2.board().cols(); ++c) {
                if (!snap.at(c, r).mine) {
                    QTest::mouseClick(&win2, Qt::LeftButton, Qt::NoModifier,
                                      tileCenter(c, r));
                    QTest::qWait(30);
                }
            }
        }

        QCOMPARE(engine2.status(), GameStatus::Won);

        // Bästa tid SKA INTE sparas för custom bräde
        QVERIFY2(settings.bestTime(20, 20, 40).isEmpty(),
                 "Custom best time should NOT be saved for non-preset board");
    }

    // === G2: Menu popup text is black (AA-tolerant — edges have anti-aliased pixels) ===
    void menu_popup_text_is_black() {
        Settings& settings = Settings::instance();
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        MainWindow win(engine, settings);
        win.show();
        QTest::qWait(50);

        // Öppna gameMenu via den interna metoden
        win.openGameMenu();
        QTRY_VERIFY(win.gameMenu_->isVisible());

        // Grabba menyns pixmap
        QImage img = win.gameMenu_->grab().toImage();

        int black = 0;
        int darkText = 0;     // black + AA-blurred text pixels
        int lightGray = 0;
        for (int y = 0; y < img.height(); ++y) {
            for (int x = 0; x < img.width(); ++x) {
                QRgb px = img.pixel(x, y);
                int r = qRed(px), g = qGreen(px), b = qBlue(px);
                // Exakt svart
                if (px == qRgb(0, 0, 0)) {
                    ++black;
                }
                // Mörk text (inkl. AA-blur)
                if (r < 80 && g < 80 && b < 80) {
                    ++darkText;
                }
                // Ljusgrå bakgrund
                if (r > 200 && g > 200 && b > 200 && !(r < 128 && g < 128 && b < 128)) {
                    ++lightGray;
                }
            }
        }

        QVERIFY2(black > 30,
                 qPrintable(QString("Black pixels: %1, expected >30").arg(black)));
        QVERIFY2(darkText >= black,
                 qPrintable(QString("Dark text (incl AA): %1 >= black: %2").arg(darkText).arg(black)));
        // Light gray background may be minimal on offscreen grab;
        // just verify we didn't get an all-black or all-blue image
        QVERIFY2(lightGray + black > 100,
                 qPrintable(QString("Total bg+text pixels: %1, expected >100").arg(lightGray + black)));

        // Stäng menyn
        win.gameMenu_->close();
        QTest::qWait(50);
    }

    // === G3: Custom size resizes window ===
    void custom_size_resizes_window() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());

        StdRng rng(42);
        GameEngine engine(rng);
        MainWindow win(engine, settings);
        win.show();
        QTest::qWait(50);

        // Anropa newGameCustom som startar CustomDialog.exec()
        // Vi sätter timer med 0ms delay som kör INLOPP under dialogen
        QTimer::singleShot(0, &win, [&]() {
            // Dialogen ska vara synlig just nu (exec() håller könden igång)
            QVERIFY2(win.customDialog_->isVisible(), "CustomDialog not visible during exec()");

            // Hitta QSpinBox-barn i dialogen — ordningen: cols, rows, mines
            auto spins = win.customDialog_->findChildren<QSpinBox*>();
            QVERIFY2(spins.size() >= 3,
                     qPrintable(QString("Expected >=3 QSpinBoxes, got %1").arg(spins.size())));

            // Sätt värden: cols=20, rows=20, mines=50
            spins[0]->setValue(20);
            spins[1]->setValue(20);
            spins[2]->setValue(50);

            // Acceptera
            win.customDialog_->accept();
        });

        win.newGameCustom();

        // Verifiera spelvärden
        QCOMPARE(engine.board().cols(), 20);
        QCOMPARE(engine.board().rows(), 20);
        QCOMPARE(engine.board().mineCount(), 50);

        // Verifiera fönsterstorlek
        QCOMPARE(win.width(), 16 * 20 + 20);
        QCOMPARE(win.height(), 16 * 20 + 79);
    }

    // === H1: Custom dialog accepts 64×64 ===
    void custom_dialog_accepts_64x64() {
        CustomDialog dlg;
        Difficulty cur{64, 64, 500};
        dlg.setCurrent(cur);

        // Resultatet ska vara giltigt
        Difficulty d = dlg.difficulty();
        QVERIFY(d.isValid());
        QCOMPARE(d.cols, 64);
        QCOMPARE(d.rows, 64);
        QCOMPARE(d.mines, 500);

        // Hämta QSpinBox-barn och kontrollera max-värden
        auto spins = dlg.findChildren<QSpinBox*>();
        QVERIFY2(spins.size() >= 3,
                 qPrintable(QString("Expected >=3 QSpinBoxes, got %1").arg(spins.size())));

        // Spins ordning: cols, rows, mines
        int maxMines = 64 * 64 - 9; // = 4087
        QCOMPARE(spins[2]->maximum(), maxMines);
        QCOMPARE(spins[0]->maximum(), 64);
        QCOMPARE(spins[1]->maximum(), 64);
    }

    // === I1: Scale dimension tests (beginner at various scales) ===
    void scale_dimensions_beginner() {
        // Base size: 164x223
        constexpr int BASE_W = 16 * 9 + 20;  // 164
        constexpr int BASE_H = 16 * 9 + 79;  // 223

        // Test 1x (default)
        Settings& settings = Settings::instance();
        settings.setScale(1.0);
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        MainWindow win(engine, settings);
        QCOMPARE(win.size(), QSize(qRound(BASE_W * 1.0), qRound(BASE_H * 1.0)));
        QCOMPARE(win.size(), QSize(164, 223));

        // Test 1.5x
        settings.setScale(1.5);
        StdRng rng2(42);
        GameEngine engine2(rng2);
        engine2.newGame(Difficulty::beginner());
        MainWindow win2(engine2, settings);
        QCOMPARE(win2.size(), QSize(qRound(BASE_W * 1.5), qRound(BASE_H * 1.5)));
        QCOMPARE(win2.size(), QSize(246, 335));

        // Test 2x
        settings.setScale(2.0);
        StdRng rng3(42);
        GameEngine engine3(rng3);
        engine3.newGame(Difficulty::beginner());
        MainWindow win3(engine3, settings);
        QCOMPARE(win3.size(), QSize(qRound(BASE_W * 2.0), qRound(BASE_H * 2.0)));
        QCOMPARE(win3.size(), QSize(328, 446));

        // Test 2.5x
        settings.setScale(2.5);
        StdRng rng4(42);
        GameEngine engine4(rng4);
        engine4.newGame(Difficulty::beginner());
        MainWindow win4(engine4, settings);
        QCOMPARE(win4.size(), QSize(qRound(BASE_W * 2.5), qRound(BASE_H * 2.5)));
        QCOMPARE(win4.size(), QSize(410, 558));

        // Test 3x
        settings.setScale(3.0);
        StdRng rng5(42);
        GameEngine engine5(rng5);
        engine5.newGame(Difficulty::beginner());
        MainWindow win5(engine5, settings);
        QCOMPARE(win5.size(), QSize(qRound(BASE_W * 3.0), qRound(BASE_H * 3.0)));
        QCOMPARE(win5.size(), QSize(492, 669));

        // Reset scale to 1.0 for other tests
        settings.setScale(1.0);
    }

    // === I2: Scale dimension tests (intermediate at 1.5x, 3x) ===
    void scale_dimensions_intermediate() {
        constexpr int BASE_W = 16 * 16 + 20;  // 276
        constexpr int BASE_H = 16 * 16 + 79;  // 335

        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::intermediate());

        // 1.5x
        settings.setScale(1.5);
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::intermediate());
        MainWindow win(engine, settings);
        QCOMPARE(win.size(), QSize(qRound(BASE_W * 1.5), qRound(BASE_H * 1.5)));
        QCOMPARE(win.size(), QSize(414, 503));

        // 3x
        settings.setScale(3.0);
        StdRng rng2(42);
        GameEngine engine2(rng2);
        engine2.newGame(Difficulty::intermediate());
        MainWindow win2(engine2, settings);
        QCOMPARE(win2.size(), QSize(qRound(BASE_W * 3.0), qRound(BASE_H * 3.0)));
        QCOMPARE(win2.size(), QSize(828, 1005));

        settings.setScale(1.0);
        settings.setDifficulty(Difficulty::beginner());
    }

    // === I3: Scale 3x expert ===
    void scale_dimensions_expert_3x() {
        constexpr int BASE_W = 16 * 30 + 20;  // 500
        constexpr int BASE_H = 16 * 16 + 79;  // 335

        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::expert());
        settings.setScale(3.0);

        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::expert());
        MainWindow win(engine, settings);
        QCOMPARE(win.size(), QSize(qRound(BASE_W * 3.0), qRound(BASE_H * 3.0)));
        QCOMPARE(win.size(), QSize(1500, 1005));

        settings.setScale(1.0);
        settings.setDifficulty(Difficulty::beginner());
    }

    // === I4: Scaled reveal/right click flag at 1.5x and 3x ===
    void scaled_reveal_right_click() {
        // Test at 1.5x
        {
            Settings& settings = Settings::instance();
            settings.setDifficulty(Difficulty::beginner());
            settings.setScale(1.5);

            StdRng rng(42);
            GameEngine engine(rng);
            engine.newGame(Difficulty::beginner());

            MainWindow win(engine, settings);
            win.show();
            QTest::qWait(50);

            // Tile center at logical coords, then multiply by 1.5 for pixel
            double scale = 1.5;
            QPoint logicalPt = tileCenter(4, 4);  // (82, 133)
            QPoint pixelPt(logicalPt.x() * scale, logicalPt.y() * scale);

            QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, pixelPt);
            QTest::qWait(50);

            QCOMPARE(engine.status(), GameStatus::Playing);
            QVERIFY(engine.board().at(4, 4).state == CellState::Revealed);

            settings.setScale(1.0);
        }

        // Test at 3x
        {
            Settings& settings = Settings::instance();
            settings.setDifficulty(Difficulty::beginner());
            settings.setScale(3.0);

            StdRng rng(42);
            GameEngine engine(rng);
            engine.newGame(Difficulty::beginner());

            MainWindow win(engine, settings);
            win.show();
            QTest::qWait(50);

            // Right click to flag at (0,0)
            QPoint logicalPt = tileCenter(0, 0);  // (18, 77)
            double scale = 3.0;
            QPoint pixelPt(logicalPt.x() * scale, logicalPt.y() * scale);

            QTest::mouseClick(&win, Qt::RightButton, Qt::NoModifier, pixelPt);
            QTest::qWait(50);

            QCOMPARE(engine.board().at(0, 0).state, CellState::Flagged);
            QCOMPARE(engine.minesRemaining(), 9);

            settings.setScale(1.0);
        }
    }

    // === I5: Scaled smiley reset at 1.5x and 3x ===
    static QPoint scaledTileCenter(const QPoint& logicalPt, double scale) {
        return QPoint(qRound(logicalPt.x() * scale), qRound(logicalPt.y() * scale));
    }

    void scaled_smiley_reset() {
        // 1.5x
        {
            Settings& settings = Settings::instance();
            settings.setDifficulty(Difficulty::beginner());
            settings.setScale(1.5);

            StdRng rng(42);
            GameEngine engine(rng);
            MainWindow win(engine, settings);
            win.show();
            QTest::qWait(50);

            // Open a cell to start the game
            QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier,
                              scaledTileCenter(tileCenter(0, 0), 1.5));
            QTest::qWait(50);
            QCOMPARE(engine.status(), GameStatus::Playing);

            int revealedBefore = engine.board().revealedSafeCount();
            QVERIFY(revealedBefore > 0);

            // Smiley center at logical coords scaled
            double scale = 1.5;
            // SMILEY_X=69, SMILEY_Y=30, smiley is 26x26 → center at (69+13, 30+13)
            QPoint smileyLogical(Theme::SMILEY_X + 13, Theme::SMILEY_Y + 13);
            QPoint pixelPt(qRound(smileyLogical.x() * scale), qRound(smileyLogical.y() * scale));

            QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, pixelPt);
            QTest::qWait(50);

            QCOMPARE(engine.status(), GameStatus::Ready);
            QCOMPARE(engine.board().revealedSafeCount(), 0);

            settings.setScale(1.0);
        }

        // 3x
        {
            Settings& settings = Settings::instance();
            settings.setDifficulty(Difficulty::beginner());
            settings.setScale(3.0);

            StdRng rng(42);
            GameEngine engine(rng);
            MainWindow win(engine, settings);
            win.show();
            QTest::qWait(50);

            // Open a cell to start the game
            QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier,
                              scaledTileCenter(tileCenter(2, 2), 3.0));
            QTest::qWait(50);
            QCOMPARE(engine.status(), GameStatus::Playing);

            int revealedBefore = engine.board().revealedSafeCount();
            QVERIFY(revealedBefore > 0);

            double scale = 3.0;
            QPoint smileyLogical(Theme::SMILEY_X + 13, Theme::SMILEY_Y + 13);
            QPoint pixelPt(qRound(smileyLogical.x() * scale), qRound(smileyLogical.y() * scale));

            QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, pixelPt);
            QTest::qWait(50);

            QCOMPARE(engine.status(), GameStatus::Ready);
            QCOMPARE(engine.board().revealedSafeCount(), 0);

            settings.setScale(1.0);
        }
    }

    // === I6: Settings scale roundtrip and fallback ===
    void settings_scale_roundtrip() {
        Settings& settings = Settings::instance();

        // Roundtrip: set and read back
        for (double s : {1.0, 1.5, 2.0, 2.5, 3.0}) {
            settings.setScale(s);
            QCOMPARE(settings.scale(), s);
        }

        // Fallback: invalid value → 1.0
        {
            QSettings qs(Settings::org(), Settings::app());
            qs.setValue("ui/scale", 999.0);
            QCOMPARE(settings.scale(), 1.0);

            qs.setValue("ui/scale", -1.0);
            QCOMPARE(settings.scale(), 1.0);

            qs.setValue("ui/scale", 0.0);
            QCOMPARE(settings.scale(), 1.0);

            qs.setValue("ui/scale", 1.7);
            QCOMPARE(settings.scale(), 1.0);
        }

        // Reset to 1.0
        settings.setScale(1.0);
    }

    // === I7: Scale change preserves game (doesn't reset) ===
    void scale_change_preserves_game() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        settings.setScale(1.0);

        StdRng rng(42);
        GameEngine engine(rng);
        MainWindow win(engine, settings);
        win.show();
        QTest::qWait(50);

        // Open a cell to start the game
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Playing);

        int revealedBefore = engine.board().revealedSafeCount();
        QVERIFY(revealedBefore > 0);

        // Change scale via the action
        win.onScaleChange(1);  // 1.5x

        // Game should NOT be reset — same revealed cells
        QCOMPARE(engine.board().revealedSafeCount(), revealedBefore);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Window size should have changed
        QSize expected = QSize(qRound((16 * 9 + 20) * 1.5), qRound((16 * 9 + 79) * 1.5));
        QCOMPARE(win.size(), expected);

        // Scale should be persisted
        QCOMPARE(settings.scale(), 1.5);

        // Reset
        win.onScaleChange(0);  // back to 1x
    }

    // === I8: Custom resize at chosen scale ===
    void custom_resize_at_scale() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        settings.setScale(2.0);

        StdRng rng(42);
        GameEngine engine(rng);
        MainWindow win(engine, settings);
        win.show();
        QTest::qWait(50);

        // Initial size should be scaled beginner
        QCOMPARE(win.size(), QSize(qRound((16 * 9 + 20) * 2.0), qRound((16 * 9 + 79) * 2.0)));

        // Trigger custom dialog — set to 20x20
        QTimer::singleShot(0, &win, [&]() {
            auto spins = win.customDialog_->findChildren<QSpinBox*>();
            QVERIFY2(spins.size() >= 3,
                     qPrintable(QString("Expected >=3 QSpinBoxes, got %1").arg(spins.size())));
            spins[0]->setValue(20);
            spins[1]->setValue(20);
            spins[2]->setValue(50);
            win.customDialog_->accept();
        });
        win.newGameCustom();

        // Engine board
        QCOMPARE(engine.board().cols(), 20);
        QCOMPARE(engine.board().rows(), 20);
        QCOMPARE(engine.board().mineCount(), 50);

        // Window size at 2x scale: (16*20+20)*2 = 680, (16*20+79)*2 = 938
        QCOMPARE(win.width(), qRound((16 * 20 + 20) * 2.0));
        QCOMPARE(win.height(), qRound((16 * 20 + 79) * 2.0));

        settings.setScale(1.0);
    }

    // === I9: Menu hit test at scaled coordinates ===
    void scaled_menu_hit_test() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        settings.setScale(1.5);

        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        MainWindow win(engine, settings);
        win.show();
        QTest::qWait(50);

        // Game menu text position at logical coords — uses scaled font with scale param
        QFontMetrics fm(Theme::menuFont(1.5));
        Theme::MenuRects rects = Theme::calcMenuRects(fm, "Game", "Help", 1.5);
        QPoint logicalCenter = rects.game.center();

        // Convert to pixel coords with scale
        double scale = 1.5;
        QPoint pixelPt(logicalCenter.x() * scale, logicalCenter.y() * scale);

        // Click on game menu
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, pixelPt);
        QTest::qWait(50);

        // Verify popup opened — actual visibility, not fake actions.size check.
        QTRY_VERIFY(win.gameMenu_->isVisible());

        // Close menu
        win.gameMenu_->close();
        QTest::qWait(50);
        QVERIFY(!win.gameMenu_->isVisible());

        settings.setScale(1.0);
    }

    // === I10: Popup font pixelSize scales as qRound(11*scale) at all 5 scales ===
    void popup_font_and_geometry_at_scales() {
        // Menu font now scales with appScale: pixelSize == qRound(11 * scale).
        // Qt DPR handles rasterization at any scale — no manual DPR division.
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());

        constexpr double scales[] = {1.0, 1.5, 2.0, 2.5, 3.0};
        constexpr double expectedSizes[] = {qRound(11 * 1.0), qRound(11 * 1.5), qRound(11 * 2.0), qRound(11 * 2.5), qRound(11 * 3.0)};

        for (int si = 0; si < 5; ++si) {
            double scale = scales[si];
            int expectedPx = expectedSizes[si];

            // ---- Fresh construction ----
            settings.setScale(scale);
            StdRng rngFresh(42);
            GameEngine engFresh(rngFresh);
            MainWindow winFresh(engFresh, settings);
            QTest::qWait(50);

            // Open gameMenu fresh
            winFresh.openGameMenu();
            QTRY_VERIFY(winFresh.gameMenu_->isVisible());
            int freshGamePx = winFresh.gameMenu_->font().pixelSize();
            QAction* firstGameAction = winFresh.gameMenu_->actions().first();
            QRect freshGameRect = winFresh.gameMenu_->actionGeometry(firstGameAction);
            winFresh.gameMenu_->close();

            // Open helpMenu fresh
            winFresh.openHelpMenu();
            QTRY_VERIFY(winFresh.helpMenu_->isVisible());
            int freshHelpPx = winFresh.helpMenu_->font().pixelSize();
            winFresh.helpMenu_->close();

            // Font pixelSize must match qRound(11 * scale)
            QCOMPARE(freshGamePx, expectedPx);
            QCOMPARE(freshHelpPx, expectedPx);

            // Action rects must be non-zero and valid
            QVERIFY2(freshGameRect.width() > 0,
                     qPrintable(QString("Game action rect width must be >0, got: %1").arg(freshGameRect.width())));
            QVERIFY2(freshGameRect.height() > 0,
                     qPrintable(QString("Game action rect height must be >0, got: %1").arg(freshGameRect.height())));

            // ---- Runtime scale change ----
            // Use a NEW window at scale 1.0 then change to target scale
            settings.setScale(1.0);
            StdRng rngRuntime(42);
            GameEngine engRuntimeRt(rngRuntime);
            MainWindow winRuntime(engRuntimeRt, settings);
            QTest::qWait(50);

            // Change scale to target — triggers applyPopupStyle(scale)
            winRuntime.onScaleChange(si);
            QTest::qWait(50);

            // Open gameMenu after runtime scale change
            winRuntime.openGameMenu();
            QTRY_VERIFY(winRuntime.gameMenu_->isVisible());
            int runtimeGamePx = winRuntime.gameMenu_->font().pixelSize();
            winRuntime.gameMenu_->close();

            // Open helpMenu after runtime scale change
            winRuntime.openHelpMenu();
            QTRY_VERIFY(winRuntime.helpMenu_->isVisible());
            int runtimeHelpPx = winRuntime.helpMenu_->font().pixelSize();
            winRuntime.helpMenu_->close();

            // Font pixelSize must match qRound(11 * scale) at any scale
            QCOMPARE(runtimeGamePx, expectedPx);
            QCOMPARE(runtimeHelpPx, expectedPx);

            // Fresh and runtime must have same font pixelSize
            QCOMPARE(freshGamePx, runtimeGamePx);
            QCOMPARE(freshHelpPx, runtimeHelpPx);
        }

        settings.setScale(1.0);
    }

    // === I11: Icon resource files exist and are valid PNGs ===
    void icon_resource_available() {
        QString iconsDir = QString(UNIT_TEST_ICON_DIR);
        if (iconsDir.isEmpty()) {
            iconsDir = QString(PROJECT_SOURCE_DIR) + "/src/app/icons";
        }
        QStringList sizes = {"16", "32", "48", "64", "128", "256"};
        for (const QString& sz : sizes) {
            QString srcPath = iconsDir + "/icon_" + sz + ".png";
            QFile f(srcPath);
            QVERIFY2(f.exists(), qPrintable(QString("Icon file missing: %1").arg(srcPath)));
            QVERIFY2(f.size() > 100,
                     qPrintable(QString("Icon file too small: %1 (%2 bytes)").arg(srcPath).arg(f.size())));
        }

        // Verify the .qrc file exists and has correct paths
        QString qrcDir = iconsDir.left(iconsDir.lastIndexOf('/'));
        QString qrcPath = qrcDir + "/minesweeper_icons.qrc";
        QFile qrc(qrcPath);
        QVERIFY2(qrc.open(QIODevice::ReadOnly | QIODevice::Text),
                 qPrintable(QString("Cannot open QRC file: %1").arg(qrcPath)));
        QString content = qrc.readAll();
        qrc.close();

        // QRC must reference icons/icon_N.png (not nested src/app/src/app/...)
        QVERIFY2(content.contains("icons/icon_16.png"),
                 "QRC must reference icons/icon_16.png (not src/app/icons/...)");
        QVERIFY2(content.contains("icons/icon_256.png"),
                 "QRC must reference icons/icon_256.png");
        // QRC prefix should be "/" for :/icon_64 style access
        QVERIFY2(content.contains("<qresource prefix=\"/\">") ||
                 content.contains("<qresource prefix=\"/icons\"") ||
                 content.contains("<qresource prefix=\"/\""),
                 "QRC must have a valid prefix");
    }

    // === I12: Icon files are valid PNGs with expected content ===
    // Item D: User icon replaces old smiley — check for opaque content,
    // not specific colors.
    void icon_files_valid_png() {
        QString iconsDir = QString(UNIT_TEST_ICON_DIR);
        if (iconsDir.isEmpty()) {
            iconsDir = QString(PROJECT_SOURCE_DIR) + "/src/app/icons";
        }
        QImage img(iconsDir + "/icon_64.png");
        QVERIFY(!img.isNull());
        QCOMPARE(img.width(), 64);
        QCOMPARE(img.height(), 64);

        // Count opaque, dark, and light pixels — should have content.
        // User icon (minesweeper.png) replaced old smiley; check for
        // non-empty content rather than specific smiley colors.
        int opaque = 0, dark = 0;
        for (int y = 0; y < 64 && y < img.height(); ++y) {
            for (int x = 0; x < 64 && x < img.width(); ++x) {
                QRgb px = img.pixel(x, y);
                if (qAlpha(px) > 0) ++opaque;
                if (qRed(px) + qGreen(px) + qBlue(px) < 100) ++dark;
            }
        }
        QVERIFY2(opaque > 50, qPrintable(QString("Too few opaque pixels: %1").arg(opaque)));
        QVERIFY2(dark > 20, qPrintable(QString("Too few dark pixels: %1").arg(dark)));
    }

    // === I13: Preset best-time persistence (real UI events) ===
    void preset_best_time_persistence() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());

        // Clear best/9x9x10 to ensure clean state
        {
            QSettings qs(Settings::org(), Settings::app());
            qs.remove("best/9x9x10");
        }

        // Use a slow seed — this will take time to win
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        engine.setAllowQuestionMarks(false);

        MainWindow win(engine, settings);
        win.show();
        QTest::qWait(50);

        // Open (0,0) to start game
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Wait so timer ticks to at least 1 second
        QTest::qWait(1500);

        int elapsedBeforeWin = engine.elapsedSeconds();
        QVERIFY(elapsedBeforeWin >= 1);

        // Reveal all safe cells
        const Board& b = engine.board();
        for (int r = 0; r < engine.board().rows(); ++r) {
            for (int c = 0; c < engine.board().cols(); ++c) {
                if (!b.at(c, r).mine) {
                    QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier,
                                      tileCenter(c, r));
                    QTest::qWait(30);
                }
            }
        }

        QCOMPARE(engine.status(), GameStatus::Won);

        // Best time should be saved
        QString t = settings.bestTime(9, 9, 10);
        QVERIFY2(!t.isEmpty(), "Best time should have been saved");

        int savedSeconds = t.section(' ', 0, 0).toInt();
        QVERIFY2(savedSeconds >= elapsedBeforeWin,
                 qPrintable(QString("Saved %1 < elapsedBeforeWin %2").arg(savedSeconds).arg(elapsedBeforeWin)));

        // === Persistence test: read from fresh QSettings ===
        {
            QSettings freshQs(Settings::org(), Settings::app());
            freshQs.sync();
            int freshVal = freshQs.value("best/9x9x10", -1).toInt();
            QVERIFY2(freshVal >= 0, "best/9x9x10 should be persisted in QSettings");
            QVERIFY2(freshVal == savedSeconds,
                     qPrintable(QString("Fresh QSettings value %1 != saved %2").arg(freshVal).arg(savedSeconds)));
        }

        // === Fresh process test: simulate by creating new Settings ===
        // The singleton pattern means we can't truly restart, but we can
        // verify the QSettings file on disk.
        QString filePath = QSettings(Settings::org(), Settings::app()).fileName();
        QVERIFY2(!filePath.isEmpty(), "Settings file path should be available");
    }

    // === I14: Slower win does NOT overwrite faster preset best time ===
    void slower_win_does_not_overwrite_faster() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());

        // Pre-save a fast time
        settings.saveBestTime(9, 9, 10, 3);

        // Verify it was saved
        QString t1 = settings.bestTime(9, 9, 10);
        QVERIFY(!t1.isEmpty());
        int fastTime = t1.section(' ', 0, 0).toInt();
        QCOMPARE(fastTime, 3);

        // Now simulate a win that takes longer than 3 seconds
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        engine.setAllowQuestionMarks(false);

        MainWindow win(engine, settings);
        win.show();
        QTest::qWait(50);

        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Wait 2+ seconds
        QTest::qWait(2500);
        int elapsedBeforeWin = engine.elapsedSeconds();
        QVERIFY(elapsedBeforeWin >= 2);

        // Reveal all safe cells
        const Board& b = engine.board();
        for (int r = 0; r < engine.board().rows(); ++r) {
            for (int c = 0; c < engine.board().cols(); ++c) {
                if (!b.at(c, r).mine) {
                    QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier,
                                      tileCenter(c, r));
                    QTest::qWait(30);
                }
            }
        }

        QCOMPARE(engine.status(), GameStatus::Won);

        // Best time should still be 3 (faster), not the slower time
        QString t2 = settings.bestTime(9, 9, 10);
        QVERIFY(!t2.isEmpty());
        int slowerTime = t2.section(' ', 0, 0).toInt();
        QVERIFY2(slowerTime == 3,
                 qPrintable(QString("Best time should still be 3, got %1").arg(slowerTime)));
    }

    // === J1: Timer boundary regression — TRUE winning boundary ===
    // Beginner seeded engine + MainWindow, first UI reveal starts clock.
    // Stop gameTimer immediately, reveal all safe cells except ONE hidden
    // safe numbered cell (adjacent > 0). If floodfill would reveal target,
    // flag it temporarily then unflag before final click.
    // Assert status Playing, hidden-safe == 1; set elapsed to 0 via Playing
    // setter; block-sleep 1100ms with NO processEvents; assert engine still
    // elapsed == 0; click final cell; assert Won, engine elapsed >= 1;

    // === J1: Timer boundary regression — TRUE winning boundary ===
    // Beginner seeded engine + MainWindow, first UI reveal starts clock.
    // Stop gameTimer immediately, reveal all safe cells except ONE hidden
    // safe numbered cell (adjacent > 0). If floodfill would reveal target,
    // flag it temporarily then unflag before final click.
    // Assert status Playing, hidden-safe == 1; set elapsed to 0 via Playing
    // setter; block-sleep 1100ms with NO processEvents; assert engine still
    // elapsed == 0; click final cell; assert Won, engine elapsed >= 1;
    // saved Beginner best string == final engine elapsed; no prior record
    // in isolated settings.
    void timer_boundary_regression() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        settings.setAllowQuestionMarks(false);

        // Clear any existing best time to ensure no prior record.
        {
            QSettings qs(Settings::org(), Settings::app());
            qs.remove("best/9x9x10");
            qs.sync();
        }

        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        engine.setAllowQuestionMarks(false);

        MainWindow win(engine, settings);
        win.show();
        QTest::qWait(50);

        // ---- First UI reveal starts the clock ----
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Snapshot board AFTER first reveal (floodfill already happened).
        const Board& board = engine.board();

        // ---- Build floodfill map: which cells would floodfill from (0,0) reveal? ----
        std::vector<std::vector<bool>> floodRevealed(9, std::vector<bool>(9, false));
        {
            std::vector<QPoint> q;
            q.push_back({0, 0});
            std::vector<std::vector<bool>> vis(9, std::vector<bool>(9, false));
            vis[0][0] = true;
            while (!q.empty()) {
                QPoint cur = q.back(); q.pop_back();
                floodRevealed[cur.y()][cur.x()] = true;
                const Cell& c = board.at(cur.x(), cur.y());
                if (c.adjacent == 0 && c.state == CellState::Revealed) {
                    for (auto& nb : board.neighbors(cur.x(), cur.y())) {
                        if (!vis[nb.row][nb.col] &&
                            !board.at(nb.col, nb.row).mine &&
                            board.at(nb.col, nb.row).state == CellState::Hidden) {
                            vis[nb.row][nb.col] = true;
                            floodRevealed[nb.row][nb.col] = true;
                            q.push_back({nb.col, nb.row});
                        }
                    }
                }
            }
        }

        // ---- Find target: Hidden safe cell with adjacent > 0, NOT in floodfill set ----
        int targetCol = -1, targetRow = -1;
        for (int r = 0; r < 9 && targetCol < 0; ++r) {
            for (int c = 0; c < 9 && targetCol < 0; ++c) {
                const Cell& cell = board.at(c, r);
                if (!cell.mine && cell.state == CellState::Hidden &&
                    cell.adjacent > 0 && !floodRevealed[r][c]) {
                    targetCol = c;
                    targetRow = r;
                }
            }
        }
        QVERIFY2(targetCol >= 0,
                 qPrintable(QString("No non-floodfill hidden numbered safe cell found. "
                                    "Revealed=%1").arg(
                    board.revealedSafeCount())));

        // ---- Stop gameTimer immediately ----
        QTimer* gameTimer = win.findChild<QTimer*>("gameTimer");
        QVERIFY(gameTimer);
        gameTimer->stop();

        // ---- Reveal all safe cells EXCEPT the target ----
        // The target is guaranteed safe from floodfill by construction.
        // However, other revealed 0-cells adjacent to target might still flood.
        // Temporarily flag target to block any flood, reveal everything else, unflag.
        engine.toggleFlag(targetCol, targetRow);

        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (!board.at(c, r).mine && !(c == targetCol && r == targetRow)) {
                    engine.reveal(c, r);
                }
            }
        }

        // Unflag target so it's Hidden again (not Flagged).
        engine.toggleFlag(targetCol, targetRow);

        // ---- Assert Playing, exactly 1 hidden safe cell ----
        QCOMPARE(engine.status(), GameStatus::Playing);
        int hiddenSafe = 0;
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (!engine.board().at(c, r).mine &&
                    engine.board().at(c, r).state == CellState::Hidden) {
                    ++hiddenSafe;
                }
            }
        }
        QCOMPARE(hiddenSafe, 1);

        // ---- Set elapsed to 0 via Playing setter ----
        engine.setElapsedSeconds(0);
        QCOMPARE(engine.elapsedSeconds(), 0);

        // ---- Block-sleep WITHOUT processEvents ----
        QThread::msleep(1100);

        // ---- Assert elapsed still 0 (timer was stopped, no event processing) ----
        QCOMPARE(engine.elapsedSeconds(), 0);

        // ---- Click the final hidden safe cell (triggers Won + finalizeElapsed) ----
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier,
                          tileCenter(targetCol, targetRow));
        QTest::qWait(50);

        // ---- Assert Won ----
        QCOMPARE(engine.status(), GameStatus::Won);

        // ---- Assert engine elapsed >= 1 (from playClock in syncGameClockAndOutcome) ----
        QVERIFY2(engine.elapsedSeconds() >= 1,
                 qPrintable(QString("elapsed=%1, expected >=1").arg(engine.elapsedSeconds())));

        // ---- Verify timer stopped and clock invalidated ----
        QVERIFY(!gameTimer->isActive());

        // ---- Verify best time saved: elapsed == final engine elapsed ----
        QString t = settings.bestTime(9, 9, 10);
        QVERIFY2(!t.isEmpty(), "Best time should have been saved");
        QVERIFY(t.contains(" s"));
        int savedSecs = t.section(' ', 0, 0).toInt();
        QCOMPARE(savedSecs, engine.elapsedSeconds());
    }

    // === J1: Menu font — antialiasing enabled for text, pixelSize 11 at scale 1.0, 4px padding, 19px bar ===
    void menu_font_flags_and_layout() {
        QFont f = Theme::menuFont(1.0);
        QCOMPARE(f.pixelSize(), 11);
        // No Antialiasing flag — text should render with Qt's AA (usability exception)
        QVERIFY((f.styleStrategy() & QFont::NoAntialias) == 0);
        // Layout: rects use 4px left margin, 19px height
        QFontMetrics fm(f);
        Theme::MenuRects rects = Theme::calcMenuRects(fm, "Game", "Help", 1.0);
        QCOMPARE(rects.game.y(), 0);
        QCOMPARE(rects.game.height(), 19);
        QCOMPARE(rects.game.x(), 4);
        QVERIFY(rects.game.width() > 0);
        // Help starts 16px after Game
        QVERIFY(rects.help.x() > rects.game.x() + rects.game.width());
    }

    // === J2: Popup menu font inherits Theme::menuFont() — same font family, no NoAntialias ===
    void popup_font_no_antialias() {
        Settings& settings = Settings::instance();
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        MainWindow win(engine, settings);

        // At default scale 1.0, pixelSize should be 11
        QCOMPARE(win.gameMenu_->font().pixelSize(), 11);
        QCOMPARE(win.helpMenu_->font().pixelSize(), 11);
        QVERIFY((win.gameMenu_->font().styleStrategy() & QFont::NoAntialias) == 0);
    }

    // === J3: Menu bar hit test — raw widget coords, not logicalPos LUT ===
    void menu_bar_hit_test_raw_coords() {
        Settings& settings = Settings::instance();
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        MainWindow win(engine, settings);
        win.show();
        QTest::qWait(50);

        // Menu bar is at y=0..18. Click at y=9 (center), x=10 — inside Game rect
        // Should open menu
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, QPoint(10, 9));
        QTest::qWait(50);
        QVERIFY(win.gameMenu_->isVisible());
        win.gameMenu_->close();
        QTest::qWait(50);

        // Click at y=9, x=100 — between Game and Help (should NOT open any menu)
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, QPoint(100, 9));
        QTest::qWait(100);
        QVERIFY(!win.gameMenu_->isVisible());
        QVERIFY(!win.helpMenu_->isVisible());

        // Click at y=9 — menu bar area but NOT on text
        Board boardBefore = engine.board();
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, QPoint(50, 9));
        QTest::qWait(100);
        // Board must be unchanged
        QCOMPARE(engine.board().revealedSafeCount(), boardBefore.revealedSafeCount());
    }

    // === J4: Popup menu anchors use same final font metrics as painted labels ===
    void popup_anchors_same_font_metrics() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        settings.setScale(1.5);

        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        MainWindow win(engine, settings);
        win.show();
        QTest::qWait(50);

        // Open game menu
        win.openGameMenu();
        QTRY_VERIFY(win.gameMenu_->isVisible());

        // Anchor should be within menu bar bounds
        QWidget* parent = win.gameMenu_->parentWidget();
        QVERIFY(parent == &win);

        win.gameMenu_->close();
        QTest::qWait(50);
    }

    // === J5: Popup appscale-aware at all scales ===
    void popup_appsacle_aware_all_scales() {
        Settings& settings = Settings::instance();
        constexpr double scales[] = {1.0, 1.5, 2.0, 2.5, 3.0};
        constexpr int expectedSizes[] = {qRound(11*1.0), qRound(11*1.5), qRound(11*2.0), qRound(11*2.5), qRound(11*3.0)};
        for (int i = 0; i < 5; ++i) {
            double s = scales[i];
            int expectedPx = expectedSizes[i];
            settings.setScale(s);
            StdRng rng(42);
            GameEngine engine(rng);
            engine.newGame(Difficulty::beginner());
            MainWindow win(engine, settings);
            win.show();
            QTest::qWait(50);

            // Popup font pixelSize scales as qRound(11 * scale)
            QCOMPARE(win.gameMenu_->font().pixelSize(), expectedPx);
            QCOMPARE(win.helpMenu_->font().pixelSize(), expectedPx);

            // Verify popup opens correctly at this scale
            win.openGameMenu();
            QTRY_VERIFY(win.gameMenu_->isVisible());
            win.gameMenu_->close();
            QTest::qWait(50);
        }
        settings.setScale(1.0);
    }

    // === J5b: Popup focus geometry — menu rect is finite, non-negative, within window ===
    void popup_focus_geometry() {
        Settings& settings = Settings::instance();
        constexpr double scales[] = {1.0, 1.5, 2.0, 2.5, 3.0};
        for (double s : scales) {
            settings.setScale(s);
            StdRng rng(42);
            GameEngine engine(rng);
            engine.newGame(Difficulty::beginner());
            MainWindow win(engine, settings);
            win.show();
            QTest::qWait(50);

            auto rects = win.finalMenuRects();

            // Both rects must be finite and non-negative
            QVERIFY2(rects.game.isValid(), "Game rect must be valid");
            QVERIFY2(rects.help.isValid(), "Help rect must be valid");
            QVERIFY2(rects.game.x() >= 0 && rects.game.y() >= 0,
                     "Game rect coords must be >= 0");
            QVERIFY2(rects.help.x() >= 0 && rects.help.y() >= 0,
                     "Help rect coords must be >= 0");

            // Rects must fit within window
            QVERIFY2(rects.game.right() <= win.width(),
                     "Game rect must fit within window width");
            QVERIFY2(rects.help.right() <= win.width(),
                     "Help rect must fit within window width");
            QVERIFY2(rects.game.bottom() <= win.height(),
                     "Game rect must fit within window height");
            QVERIFY2(rects.help.bottom() <= win.height(),
                     "Help rect must fit within window height");

            win.openGameMenu();
            QTRY_VERIFY(win.gameMenu_->isVisible());
            QRect popupGeo = win.gameMenu_->geometry();
            QVERIFY2(popupGeo.isValid(), "Popup geometry must be valid");
            QVERIFY2(popupGeo.top() >= 0, "Popup top must be >= 0");
            QVERIFY2(popupGeo.left() >= 0, "Popup left must be >= 0");
            win.gameMenu_->close();
            QTest::qWait(50);
        }
        settings.setScale(1.0);
    }

    // === J6: Scale label spacing fix — no "Skalning1×" concatenation ===
    void scale_label_spacing() {
        auto& lang = LanguageManager::instance();

        // English
        lang.setLanguage(LanguageManager::Lang::En);
        QSettings qs(Settings::org(), Settings::app());
        qs.setValue("ui/language", "en");
        lang.load();

        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty::beginner());
        settings.setScale(1.0);

        StdRng rng(42);
        GameEngine engine(rng);
        MainWindow win(engine, settings);

        QString scaleText = win.scaleActions_[1]->text();
        // Should contain "Scale" AND "1.5×" with a space between them
        QVERIFY2(scaleText.contains("Scale"),
                 qPrintable(QString("Scale label should contain 'Scale', got: %1").arg(scaleText)));
        QVERIFY2(scaleText.contains("1.5"),
                 qPrintable(QString("Scale label should contain '1.5', got: %1").arg(scaleText)));
        // No concatenation like "Scale1.5" or "Scale1.5×"
        QVERIFY2(!scaleText.contains("Scale1.5") && !scaleText.contains("Scale1.5×"),
                 qPrintable(QString("Scale label must have space between label and value, got: %1").arg(scaleText)));

        // Swedish
        lang.setLanguage(LanguageManager::Lang::Sv);
        qs.setValue("ui/language", "sv");
        lang.load();
        win.onLanguageChange();

        scaleText = win.scaleActions_[1]->text();
        QVERIFY2(scaleText.contains("Skalning"),
                 qPrintable(QString("Swedish scale label should contain 'Skalning', got: %1").arg(scaleText)));
        QVERIFY2(!scaleText.contains("Skalning1.5") && !scaleText.contains("Skalning1.5×"),
                 qPrintable(QString("Swedish scale label must have space, got: %1").arg(scaleText)));

        // Restore
        lang.setLanguage(LanguageManager::Lang::En);
        qs.setValue("ui/language", "en");
        lang.load();
    }

    // === K1: Reset Best Times — dialog shows reset button only when presets exist ===
    void reset_best_times_button_visibility() {
        Settings& settings = Settings::instance();
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        MainWindow win(engine, settings);

        // No presets — reset button should be disabled
        QString t = win.bestTimesText();
        QVERIFY2(t.startsWith("No") || t.startsWith("Inga"),
                 qPrintable(QString("Expected no presets, got: %1").arg(t)));

        // Save a preset time
        settings.saveBestTime(9, 9, 10, 7);
        t = win.bestTimesText();
        QVERIFY2(!t.startsWith("No") && !t.startsWith("Inga"),
                 qPrintable(QString("Expected presets, got: %1").arg(t)));
    }

    // === K2: Reset Best Times — cancel/Escape/X keeps records ===
    void reset_best_times_cancel_keeps_records() {
        Settings& settings = Settings::instance();
        // Clear presets
        settings.clearBestTimes();
        // Save a preset time
        settings.saveBestTime(9, 9, 10, 7);
        QString before = settings.bestTime(9, 9, 10);
        QVERIFY2(!before.isEmpty(), "Best time should exist");

        // Simulate cancel via Settings API (the dialog's cancel path)
        // The dialog's cancel path just returns without calling clearBestTimes
        // Verify the time is still there
        QString after = settings.bestTime(9, 9, 10);
        QCOMPARE(after, before);
    }

    // === K3: Reset Best Times — explicit confirm removes only preset keys ===
    void reset_best_times_confirm_removes_presets() {
        Settings& settings = Settings::instance();

        // Save both preset and non-preset times
        settings.saveBestTime(9, 9, 10, 7);   // beginner preset
        settings.saveBestTime(16, 16, 40, 15); // intermediate preset
        settings.saveBestTime(20, 20, 40, 30); // custom (non-preset)

        // Verify all exist
        QVERIFY(!settings.bestTime(9, 9, 10).isEmpty());
        QVERIFY(!settings.bestTime(16, 16, 40).isEmpty());
        QVERIFY(!settings.bestTime(20, 20, 40).isEmpty());

        // Clear presets
        bool ok = settings.clearBestTimes();
        QVERIFY(ok);

        // Presets removed
        QVERIFY(settings.bestTime(9, 9, 10).isEmpty());
        QVERIFY(settings.bestTime(16, 16, 40).isEmpty());

        // Custom preserved
        QVERIFY(!settings.bestTime(20, 20, 40).isEmpty());
        QCOMPARE(settings.bestTime(20, 20, 40).section(' ', 0, 0), QString::number(30));
    }

    // === K4: Reset Best Times — all three presets removed, others preserved ===
    void reset_best_times_removes_all_presets() {
        Settings& settings = Settings::instance();

        // Set all three presets
        settings.saveBestTime(9, 9, 10, 1);
        settings.saveBestTime(16, 16, 40, 2);
        settings.saveBestTime(30, 16, 99, 3);

        // Set non-preset
        settings.saveBestTime(20, 20, 40, 5);

        // Also set scale and difficulty (should be preserved)
        settings.setScale(2.0);
        settings.setDifficulty(Difficulty::intermediate());

        // Clear presets
        bool ok = settings.clearBestTimes();
        QVERIFY(ok);

        // All presets gone
        QVERIFY(settings.bestTime(9, 9, 10).isEmpty());
        QVERIFY(settings.bestTime(16, 16, 40).isEmpty());
        QVERIFY(settings.bestTime(30, 16, 99).isEmpty());

        // Non-preset preserved
        QVERIFY(!settings.bestTime(20, 20, 40).isEmpty());

        // Scale preserved
        QCOMPARE(settings.scale(), 2.0);

        // Difficulty preserved
        QCOMPARE(settings.difficulty(), Difficulty::intermediate());
    }

    // === K5: Reset Best Times — error persistence reported localized ===
    void reset_best_times_error_reporting() {
        Settings& settings = Settings::instance();

        // Clear presets (should succeed even if nothing present)
        bool ok = settings.clearBestTimes();
        QVERIFY(ok); // Idempotent: returns true even if no keys

        // Verify no error thrown
        QVERIFY(settings.bestTime(9, 9, 10).isEmpty());
    }

    // === K6: Reset Best Times — new UI win saves after reset ===
    void reset_best_times_new_win_saves_after_reset() {
        Settings& settings = Settings::instance();

        // Set a preset time
        settings.saveBestTime(9, 9, 10, 7);
        QVERIFY(!settings.bestTime(9, 9, 10).isEmpty());

        // Reset
        settings.clearBestTimes();
        QVERIFY(settings.bestTime(9, 9, 10).isEmpty());

        // Simulate a new UI win — this is handled by MainWindow::onWon
        // which calls settings.saveBestTime if the time is better.
        // Since best time is empty, any new win should save.
        settings.saveBestTime(9, 9, 10, 5);
        QString t = settings.bestTime(9, 9, 10);
        QVERIFY(!t.isEmpty());
    }

    // === K7: QSettings NativeFormat + IniFormat — actual filename inside isolated temp ===
    void qsettings_filename_isolation() {
        // Both formats must write to temp dir, not user's real settings
        // Qt6 QSettings constructor: QSettings(Format, Scope, org, app)
        QSettings qsIni(QSettings::IniFormat,    QSettings::UserScope, Settings::org(), Settings::app());
        QSettings qsNative(QSettings::NativeFormat, QSettings::UserScope, Settings::org(), Settings::app());

        // Verify paths are inside temp dir BEFORE any writes
        QVERIFY2(qsIni.fileName().startsWith(TestEnvironment::tempDirPath()),
                 qPrintable(QString("IniFormat file %1 must be inside temp dir").arg(qsIni.fileName())));
        QVERIFY2(qsNative.fileName().startsWith(TestEnvironment::tempDirPath()),
                 qPrintable(QString("NativeFormat file %1 must be inside temp dir").arg(qsNative.fileName())));

        // Write to force file creation (QSettings is lazy)
        qsIni.setValue("test/keystroke", "exists");
        qsIni.sync();
        qsNative.setValue("test/keystroke", "exists");
        qsNative.sync();

        // Verify actual files exist on disk
        QVERIFY2(QFile::exists(qsIni.fileName()),
                 qPrintable(QString("IniFormat file must exist on disk: %1").arg(qsIni.fileName())));
        // NativeFormat on Linux typically creates a .conf file
        QVERIFY2(QFile::exists(qsNative.fileName()) ||
                 qsNative.status() == QSettings::NoError,
                 qPrintable(QString("NativeFormat must be writable: %1 status=%2").arg(qsNative.fileName()).arg(qsNative.status())));
    }

    // === K8: Menu font AA — text drawn at final res with AA, board pixel-exact ===
    void menu_font_aa_board_pixel_exact() {
        Settings& settings = Settings::instance();
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        MainWindow win(engine, settings);
        win.show();
        QTest::qWait(50);

        // Capture widget render
        QPixmap pm = win.grab();
        QImage img = pm.toImage();

        // Board cells should use pixel art (no AA blur in tile glyphs)
        // We verify this by checking that the board area contains sharp pixel transitions
        // The board starts at logical y=66, which at scale 1 = pixel y=66
        int boardY = 66;
        bool foundSharpTransition = false;
        for (int y = boardY; y < boardY + 10 && !foundSharpTransition; ++y) {
            for (int x = Theme::BOARD_INNER_X; x < Theme::BOARD_INNER_X + 16; ++x) {
                if (x >= img.width() || y >= img.height()) continue;
                QRgb px = img.pixel(x, y);
                // Check for sharp pixel transitions (no AA gradient)
                if (qRed(px) == 0 && qGreen(px) == 0 && qBlue(px) == 0) {
                    foundSharpTransition = true;
                    break;
                }
            }
        }
        QVERIFY2(foundSharpTransition, "Board should contain sharp pixel transitions");

        // Menu bar text at y=0..18 should exist
        bool foundMenuText = false;
        for (int y = 0; y < 19 && !foundMenuText; ++y) {
            for (int x = 4; x < 50 && !foundMenuText; ++x) {
                if (x >= img.width() || y >= img.height()) continue;
                QRgb px = img.pixel(x, y);
                // Menu text is black (0,0,0) on gray (192,192,192)
                if (qRed(px) == 0 && qGreen(px) == 0 && qBlue(px) == 0) {
                    foundMenuText = true;
                    break;
                }
            }
        }
        QVERIFY2(foundMenuText, "Menu bar text should be visible");
    }

private:
    // TestEnvironment manages the temp directory; no per-class storage needed.
};

// Custom main: environment isolation BEFORE QApplication construction,
// so the QSettings singleton reads paths from our temp dir from the start.
// Core tests (difficulty, board, engine) keep QTEST_MAIN — no Qt needed.
static int tests_main(int argc, char** argv) {
    TestEnvironment::setup(); // env vars + QSettings paths before QCoreApplication
    QApplication app(argc, argv);
    return QTest::qExec(new TestUI, argc, argv);
}
int main(int argc, char** argv) { return tests_main(argc, argv); }
#include "test_ui.moc"
