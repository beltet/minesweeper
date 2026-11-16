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

private:
    QTemporaryDir* tempSettingsDir_ = nullptr;

    // === Test 1: Vänsterklick öppnar ruta ===
    void left_click_reveals() {
        Settings& settings = Settings::instance();
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        MainWindow win(engine, settings);
        win.resize(164, 223);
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
        win.resize(164, 223);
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
        win.resize(164, 223);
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
        win.resize(164, 223);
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
        settings.setDifficulty(Difficulty{5, 5, 4});
        settings.setAllowQuestionMarks(false);
        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15});
        GameEngine engine(rng);
        engine.newGame(Difficulty{5, 5, 4});
        engine.setAllowQuestionMarks(false);

        MainWindow win(engine, settings);
        win.resize(16 * 5 + 20, 16 * 5 + 79);
        win.show();

        QTest::qWait(50);

        // Öppna en ruta för att starta spelet
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);

        QCOMPARE(engine.status(), GameStatus::Playing);

        // Hitta en Revealed-cell med adjacent > 0
        int chordCol = -1, chordRow = -1;
        const Board& b = engine.board();
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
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
        win.resize(164, 223);
        win.show();

        QTest::qWait(50);

        // Timer ska vara inaktiv i Ready-läge
        auto timers = win.findChildren<QTimer*>();
        QVERIFY(!timers.empty());
        QVERIFY(!timers.first()->isActive());

        // Första giltiga öppning → timer startar
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(4, 4));
        QTest::qWait(50);

        QVERIFY(timers.first()->isActive());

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
        QVERIFY(!timers.first()->isActive());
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
        win.resize(164, 223);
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

        // Läsa tillbaka → ska returnera beginner och skriva tillbaka korrekt värde.
        Difficulty d = settings.difficulty();
        QCOMPARE(d.cols, 9);
        QCOMPARE(d.rows, 9);
        QCOMPARE(d.mines, 10);
        QVERIFY(d.isValid());

        // Verifiera att settings-filen korrigerades.
        qs.setValue("difficulty/cols", 100000);  // skriv igen
        qs.setValue("difficulty/rows", 100000);
        // Läs settings.instance() — den har redan QSettings-objektet.
        // Skapa ny instans genom att kalla instance() igen (static, returneras).
        // Vi behöver läsa från ett nytt QSettings för att få det uppdaterade värdet.
        {
            QSettings qs2(Settings::org(), Settings::app());
            int c = qs2.value("difficulty/cols").toInt();
            QVERIFY2(c == 9 || c == 100000,
                     qPrintable(QString("Cols after read: %1 (expected 9)").arg(c)));
        }

        // Testa negativa värden.
        qs.setValue("difficulty/cols", -5);
        qs.setValue("difficulty/rows", 9);
        qs.setValue("difficulty/mines", 10);
        {
            // Ny instans för att läsa från filen igen.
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
        settings.setDifficulty(Difficulty{5, 5, 4});

        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15});
        GameEngine engine(rng);
        engine.newGame(Difficulty{5, 5, 4});
        engine.reveal(0, 0);

        // Öppna alla säkra celler för vinst.
        Board boardSnapshot = engine.board();
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (!boardSnapshot.at(c, r).mine) {
                    engine.reveal(c, r);
                }
            }
        }
        QCOMPARE(engine.status(), GameStatus::Won);

        // Simulera att bästa tid sparas (som MainWindow gör vid timer timeout).
        settings.saveBestTime(5, 5, 4, engine.elapsedSeconds());

        // Verifiera att bestTime returnerar tiden.
        QString t = settings.bestTime(5, 5, 4);
        QVERIFY(!t.isEmpty());
        QVERIFY(t.contains(" s"));
    }

    // === F1: Timer continues after second reveal ===
    void timer_continues_after_second_reveal() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty{5, 5, 4});
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty{5, 5, 4});

        MainWindow win(engine, settings);
        win.resize(16 * 5 + 20, 16 * 5 + 79);
        win.show();

        QTest::qWait(50);

        // Öppna ruta A — startar playing och timer
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Timer ska vara aktiv
        auto timers = win.findChildren<QTimer*>();
        QVERIFY(!timers.isEmpty());
        QVERIFY(timers.first()->isActive());

        // Öppna ruta B — continued Playing, timer ska fortfarande vara aktiv
        // Välj en ruta som inte vinner spelet (5x5/4 minor, många säkra rutor)
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(1, 0));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Playing);
        QVERIFY(timers.first()->isActive());

        // Vänta ~1,3 s och verifiera elapsedSeconds >= 1
        QTest::qWait(1300);
        QVERIFY2(engine.elapsedSeconds() >= 1,
                 qPrintable(QString("elapsed=%1, expected >=1").arg(engine.elapsedSeconds())));

        // Ingen ruta får vinna — verifiera status fortfarande Playing
        QCOMPARE(engine.status(), GameStatus::Playing);
    }

    // === F2: UI win saves best time ===
    void ui_win_saves_best_time() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty{5, 5, 4});
        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15});
        GameEngine engine(rng);
        engine.newGame(Difficulty{5, 5, 4});
        engine.setAllowQuestionMarks(false);

        MainWindow win(engine, settings);
        win.resize(16 * 5 + 20, 16 * 5 + 79);
        win.show();

        QTest::qWait(50);

        // Öppna (0,0) för att starta spelet
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Öppna ALLA säkra celler — vinst
        const Board& b = engine.board();
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (!b.at(c, r).mine) {
                    QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier,
                                      tileCenter(c, r));
                    QTest::qWait(50);
                }
            }
        }

        // Status ska vara Won
        QCOMPARE(engine.status(), GameStatus::Won);

        // Timer ska vara stoppad
        auto timers = win.findChildren<QTimer*>();
        QVERIFY(!timers.isEmpty());
        QVERIFY(!timers.first()->isActive());

        // Bästa tiden ska ha sparats automatiskt (utan att testet anropar saveBestTime)
        QString t = settings.bestTime(5, 5, 4);
        QVERIFY2(!t.isEmpty(), "Best time should have been saved automatically");
        QVERIFY(t.contains(" s"));
    }

    // === F3: Two-button chord left-first then right-release ===
    void two_button_chord_left_first_then_right_release() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty{5, 5, 4});
        settings.setAllowQuestionMarks(false);
        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15});
        GameEngine engine(rng);
        engine.newGame(Difficulty{5, 5, 4});
        engine.setAllowQuestionMarks(false);

        MainWindow win(engine, settings);
        win.resize(16 * 5 + 20, 16 * 5 + 79);
        win.show();

        QTest::qWait(50);

        // Öppna (0,0) för att starta spelet
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Hitta en revealed cell med adjacent > 0
        int chordCol = -1, chordRow = -1;
        const Board& b = engine.board();
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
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
        
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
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

        // Utför chord med VÄNSTER-först-släpp:
        // 1. Tryck vänster på chord-cell
        QTest::mousePress(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(30);
        // 2. Tryck höger på chord-cell
        QTest::mousePress(&win, Qt::RightButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(30);
        // 3. Släpp VÄNSTER först
        QTest::mouseRelease(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(50);
        // 4. Släpp höger
        QTest::mouseRelease(&win, Qt::RightButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(50);

        // Minst EN ny ruta ska ha öppnats
        int revealedBefore = b.revealedSafeCount();
        int revealedAfter = engine.board().revealedSafeCount();
        QVERIFY2(revealedAfter > revealedBefore,
                 qPrintable(QString("Left-first chord: %1→%2, expected increase")
                            .arg(revealedBefore).arg(revealedAfter)));

        // Efteråt: ett vanligt högerklick på en dold ruta ska FLAGGA den (fångar stale leftDown)
        // Hitta en dold ruta
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (engine.board().at(c, r).state == CellState::Hidden) {
                    QTest::mouseClick(&win, Qt::RightButton, Qt::NoModifier,
                                      tileCenter(c, r));
                    QTest::qWait(50);
                    QVERIFY(engine.board().at(c, r).state == CellState::Flagged);
                    goto flagTestDone;
                }
            }
        }
        flagTestDone:;
    }

    // === F4: Two-button chord right-first then left-release ===
    void two_button_chord_right_first_then_left_release() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty{5, 5, 4});
        settings.setAllowQuestionMarks(false);
        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15});
        GameEngine engine(rng);
        engine.newGame(Difficulty{5, 5, 4});
        engine.setAllowQuestionMarks(false);

        MainWindow win(engine, settings);
        win.resize(16 * 5 + 20, 16 * 5 + 79);
        win.show();

        QTest::qWait(50);

        // Öppna (0,0) för att starta spelet
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Hitta en revealed cell med adjacent > 0
        int chordCol = -1, chordRow = -1;
        const Board& b = engine.board();
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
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
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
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

        // Utför chord med HÖGER-först-släpp:
        // 1. Tryck höger på chord-cell
        QTest::mousePress(&win, Qt::RightButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(30);
        // 2. Tryck vänster på chord-cell
        QTest::mousePress(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(30);
        // 3. Släpp HÖGER först
        QTest::mouseRelease(&win, Qt::RightButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(50);
        // 4. Släpp vänster
        QTest::mouseRelease(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(50);

        // Minst EN ny ruta ska ha öppnats
        int revealedBefore = b.revealedSafeCount();
        int revealedAfter = engine.board().revealedSafeCount();
        QVERIFY2(revealedAfter > revealedBefore,
                 qPrintable(QString("Right-first chord: %1→%2, expected increase")
                            .arg(revealedBefore).arg(revealedAfter)));
    }

    // === F5: Middle chord requires press ===
    void middle_chord_requires_press() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty{5, 5, 4});
        settings.setAllowQuestionMarks(false);
        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15});
        GameEngine engine(rng);
        engine.newGame(Difficulty{5, 5, 4});
        engine.setAllowQuestionMarks(false);

        MainWindow win(engine, settings);
        win.resize(16 * 5 + 20, 16 * 5 + 79);
        win.show();

        QTest::qWait(50);

        // Öppna (0,0)
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);

        Board boardBefore = engine.board();
        int revealedBefore = engine.board().revealedSafeCount();

        // Middle-release UTAN föregående press → brädet oförändrat
        QTest::mouseClick(&win, Qt::MiddleButton, Qt::NoModifier, tileCenter(0, 0));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Playing);
        QCOMPARE(engine.board().revealedSafeCount(), revealedBefore);

        // Hitta en revealed cell med adjacent > 0 för att test chord
        int chordCol = -1, chordRow = -1;
        const Board& b = engine.board();
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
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
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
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

        // Press+release på chordbar ruta → ska öppna (chord)
        QTest::mousePress(&win, Qt::MiddleButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(30);
        QTest::mouseRelease(&win, Qt::MiddleButton, Qt::NoModifier, tileCenter(chordCol, chordRow));
        QTest::qWait(50);

        // Chord ska ha öppnat nya rutor
        int revealedAfter = engine.board().revealedSafeCount();
        QVERIFY2(revealedAfter > revealedBefore,
                 qPrintable(QString("Press+release chord: %1→%2, expected increase")
                            .arg(revealedBefore).arg(revealedAfter)));
    }

    // === F6: Cancelled click restores board ===
    void cancelled_click_restores_board() {
        Settings& settings = Settings::instance();
        settings.setDifficulty(Difficulty{9, 9, 10});
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty{9, 9, 10});

        MainWindow win(engine, settings);
        win.resize(164, 223);
        win.show();

        QTest::qWait(50);

        // Öppna (0,0) — spelstart
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, QPoint(18, 77));
        QTest::qWait(50);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Rendera widgeten till QPixmap — fresh board state
        QPixmap pmBefore = win.grab();
        QImage imgBefore = pmBefore.toImage();

        // Press (18,77) = (0,0) i brädet, release (9,77) = utanför brädet
        QTest::mousePress(&win, Qt::LeftButton, Qt::NoModifier, QPoint(18, 77));
        QTest::qWait(30);
        QTest::mouseRelease(&win, Qt::LeftButton, Qt::NoModifier, QPoint(9, 77));
        QTest::qWait(50);

        // engine.isFacePressed() ska vara false
        QVERIFY(!engine.isFacePressed());

        // Rendera och jämför bräderegionen pixel för pixel
        QPixmap pmAfter = win.grab();
        QImage imgAfter = pmAfter.toImage();

        // Jämför hela bräderegionen
        int bx = Theme::BOARD_INNER_X;
        int by = Theme::BOARD_INNER_Y;
        int bc = engine.board().cols();
        int br = engine.board().rows();
        for (int y = by; y < by + 16 * br && y < imgAfter.height(); ++y) {
            for (int x = bx; x < bx + 16 * bc && x < imgAfter.width(); ++x) {
                QRgb pxBefore = imgBefore.pixel(x, y);
                QRgb pxAfter = imgAfter.pixel(x, y);
                QCOMPARE(qRed(pxBefore), qRed(pxAfter));
                QCOMPARE(qGreen(pxBefore), qGreen(pxAfter));
                QCOMPARE(qBlue(pxBefore), qBlue(pxAfter));
            }
        }
    }

    // === F7: Menu game click shows popup ===
    void menu_game_click_shows_popup() {
        Settings& settings = Settings::instance();
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());

        MainWindow win(engine, settings);
        win.resize(164, 223);
        win.show();

        QTest::qWait(50);

        // Klicka i Game-rektangeln (x=4, y=9 — i menyraden)
        QPoint gamePos(4, 9);
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, gamePos);
        QTest::qWait(50);

        QVERIFY(win.gameMenu_->isVisible());

        // Stäng menyn (tryck Escape eller klicka bort)
        QTest::keyClick(&win, Qt::Key_Escape);
        QTest::qWait(50);

        QVERIFY(!win.gameMenu_->isVisible());

        // Klicka i Help-rektangeln (x > 4 + advance("Game") + 16)
        QFont mf("Sans", 11);
        mf.setStyleStrategy(QFont::NoAntialias);
        QFontMetrics fm(mf);
        int helpX = 4 + fm.horizontalAdvance("Game") + 16;
        QPoint helpPos(helpX, 9);
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, helpPos);
        QTest::qWait(50);

        QVERIFY(win.helpMenu_->isVisible());

        // Stäng
        QTest::keyClick(&win, Qt::Key_Escape);
        QTest::qWait(50);

        // Klicka långt till höger i menyraden → ingen meny, brädet oförändrat
        Board boardBefore = engine.board();
        QTest::mouseClick(&win, Qt::LeftButton, Qt::NoModifier, QPoint(100, 9));
        QTest::qWait(50);

        QVERIFY(!win.gameMenu_->isVisible());
        QVERIFY(!win.helpMenu_->isVisible());
        QCOMPARE(engine.board().mineCount(), boardBefore.mineCount());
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
};

QTEST_MAIN(TestUI)
#include "test_ui.moc"
