#include <QtTest/QtTest>
#include <vector>
#include "GameEngine.h"
#include "Rng.h"
#include "../Tests/TestEnvironment.h"

class TestEngine : public QObject {
    Q_OBJECT
private slots:
    // ---- newGame ----

    void newGame_resetsAll() {
        StdRng rng(12345);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        QCOMPARE(engine.status(), GameStatus::Ready);
        QCOMPARE(engine.difficulty(), d);
        QCOMPARE(engine.elapsedSeconds(), 0);
        QCOMPARE(engine.minesRemaining(), 10);
        QCOMPARE(engine.board().cols(), 9);
        QCOMPARE(engine.board().rows(), 9);
        QCOMPARE(engine.board().mineCount(), 10);
    }

    void newGame_clearsBoard() {
        StdRng rng(12345);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        engine.reveal(4, 4);
        QCOMPARE(engine.status(), GameStatus::Playing);

        engine.newGame(d);
        QCOMPARE(engine.status(), GameStatus::Ready);
    }

    // ---- first reveal always safe ----

    void firstRevealAlwaysSafe_seeds() {
        for (uint32_t seed = 0; seed < 200; ++seed) {
            StdRng rng(seed);
            GameEngine engine(rng);
            Difficulty d = Difficulty::beginner();
            engine.newGame(d);

            for (int r = 0; r < 9; ++r) {
                for (int c = 0; c < 9; ++c) {
                    QCOMPARE(engine.status(), GameStatus::Ready);
                    engine.reveal(c, r);
                    QCOMPARE(engine.status(), GameStatus::Playing);
                    QVERIFY(!engine.board().at(c, r).mine);
                    engine.newGame(d);
                }
            }
        }
    }

    // ---- timer ----

    void timer_onlyTicksInPlaying() {
        StdRng rng(42);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        QCOMPARE(engine.elapsedSeconds(), 0);

        // In Ready, tick does nothing
        engine.tick();
        QCOMPARE(engine.elapsedSeconds(), 0);

        // Trigger game
        engine.reveal(4, 4);
        QCOMPARE(engine.status(), GameStatus::Playing);

        engine.tick();
        QCOMPARE(engine.elapsedSeconds(), 1);
        for (int i = 0; i < 3; ++i) engine.tick();
        QCOMPARE(engine.elapsedSeconds(), 4);
    }

    void timer_clampsAt999() {
        StdRng rng(42);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        engine.reveal(4, 4);

        for (int i = 0; i < 999; ++i) {
            engine.tick();
        }
        QCOMPARE(engine.elapsedSeconds(), 999);

        engine.tick();
        engine.tick();
        engine.tick();
        QCOMPARE(engine.elapsedSeconds(), 999);
    }

    void timer_stopsOnLost() {
        // Use StdRng with seed that creates a more spread-out board
        // so the game doesn't end before we can test timer
        StdRng rng(98765);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        engine.reveal(4, 4);
        QCOMPARE(engine.status(), GameStatus::Playing);

        for (int i = 0; i < 50; ++i) engine.tick();
        QCOMPARE(engine.elapsedSeconds(), 50);

        // Click a mine
        for (int r = 0; r < 9; ++r) {
            bool done = false;
            for (int c = 0; c < 9; ++c) {
                if (engine.board().at(c, r).mine) {
                    engine.reveal(c, r);
                    done = true;
                    break;
                }
            }
            if (done) break;
        }
        QCOMPARE(engine.status(), GameStatus::Lost);

        engine.tick();
        QCOMPARE(engine.elapsedSeconds(), 50);  // unchanged
    }

    void timer_stopsOnWon() {
        // Konstruera en faktisk vinst: 5x5-bräda, 4 minor.
        // Öppna alla säkra celler — då vinner vi och timern ska stoppa.
        Difficulty d = Difficulty{5, 5, 4};
        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15});
        GameEngine engine(rng);
        engine.newGame(d);
        engine.reveal(0, 0);
        QCOMPARE(engine.status(), GameStatus::Playing);

        const Board& b = engine.board();
        // Öppna ALLA säkra celler för att uppnå vinst.
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (!b.at(c, r).mine) {
                    engine.reveal(c, r);
                }
            }
        }
        QCOMPARE(engine.status(), GameStatus::Won);

        // Fast-forward some ticks — elapsed ska vara oförändrat
        int timeBefore = engine.elapsedSeconds();
        engine.tick();
        engine.tick();
        engine.tick();
        int timeAfter = engine.elapsedSeconds();
        QCOMPARE(timeAfter, timeBefore);  // timer stopped on Won

        // Inte Lost — vi testar specifikt Won.
        QVERIFY(engine.status() != GameStatus::Lost);
    }

    // ---- minesRemaining ----

    void minesRemaining_followsFlags() {
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        QCOMPARE(engine.minesRemaining(), 10);

        engine.toggleFlag(0, 0);
        QCOMPARE(engine.minesRemaining(), 9);
        engine.toggleFlag(1, 0);
        QCOMPARE(engine.minesRemaining(), 8);
        // Toggle back (Flagged -> Hidden)
        engine.toggleFlag(0, 0);
        QCOMPARE(engine.minesRemaining(), 9);
    }

    void minesRemaining_canBeNegative() {
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(Difficulty::beginner());
        for (int i = 0; i < 15; ++i) {
            engine.toggleFlag(i % 9, i / 9);
        }
        QCOMPARE(engine.minesRemaining(), -5);
    }

    // ---- loss detection ----

    void loss_onMineClick() {
        StdRng rng(98765);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        engine.reveal(4, 4);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Click a mine
        for (int r = 0; r < 9; ++r) {
            bool done = false;
            for (int c = 0; c < 9; ++c) {
                if (engine.board().at(c, r).mine) {
                    engine.reveal(c, r);
                    done = true;
                    break;
                }
            }
            if (done) break;
        }
        QCOMPARE(engine.status(), GameStatus::Lost);
    }

    void loss_allMinesRevealed() {
        StdRng rng(98765);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        engine.reveal(4, 4);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Find and click a mine
        int mineC = -1, mineR = -1;
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (engine.board().at(c, r).mine) {
                    mineC = c; mineR = r;
                    goto mineFound;
                }
            }
        }
        mineFound:;
        QVERIFY(mineC >= 0);

        engine.reveal(mineC, mineR);
        QCOMPARE(engine.status(), GameStatus::Lost);

        // All mines should be revealed
        int mineRevealed = 0;
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (engine.board().at(c, r).mine) {
                    QCOMPARE(static_cast<int>(engine.board().at(c, r).state),
                             static_cast<int>(CellState::Revealed));
                    ++mineRevealed;
                }
            }
        }
        QCOMPARE(mineRevealed, 10);
    }

    void loss_explodedFlagSet() {
        StdRng rng(98765);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        engine.reveal(4, 4);

        // Find and click a mine
        int mineC = -1, mineR = -1;
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (engine.board().at(c, r).mine) {
                    mineC = c; mineR = r;
                    goto mineFound;
                }
            }
        }
        mineFound:;
        QVERIFY(mineC >= 0);

        engine.reveal(mineC, mineR);
        QCOMPARE(engine.status(), GameStatus::Lost);

        // The clicked mine should have exploded=true
        bool foundExploded = false;
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (engine.board().at(c, r).exploded) {
                    QVERIFY(engine.board().at(c, r).mine);
                    foundExploded = true;
                }
            }
        }
        QVERIFY(foundExploded);
    }

    // ---- input ignored after Won/Lost ----

    void inputIgnoredAfterLost() {
        StdRng rng(98765);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        engine.reveal(4, 4);

        // Click a mine
        for (int r = 0; r < 9; ++r) {
            bool done = false;
            for (int c = 0; c < 9; ++c) {
                if (engine.board().at(c, r).mine) {
                    engine.reveal(c, r);
                    done = true;
                    break;
                }
            }
            if (done) break;
        }
        QCOMPARE(engine.status(), GameStatus::Lost);

        // Input ignored
        engine.reveal(1, 1);
        QCOMPARE(engine.status(), GameStatus::Lost);
        engine.toggleFlag(0, 0);
        QCOMPARE(engine.status(), GameStatus::Lost);
        engine.chord(1, 1);
        QCOMPARE(engine.status(), GameStatus::Lost);
    }

    void inputIgnoredAfterWon() {
        // Konstruera en faktisk vinst och verifiera att inmatning ignoreras.
        // Jämför full snapshot före och efter.
        Difficulty d = Difficulty{5, 5, 4};
        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15});
        GameEngine engine(rng);
        engine.newGame(d);
        engine.reveal(0, 0);

        const Board& b = engine.board();
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (!b.at(c, r).mine) {
                    engine.reveal(c, r);
                }
            }
        }
        QCOMPARE(engine.status(), GameStatus::Won);

        // Ta snapshot av brädet innan ytterligare inmatning
        Board boardBefore = engine.board();

        // Ytterligare inmatning ska ignoreras
        engine.reveal(1, 1);
        engine.toggleFlag(2, 2);
        engine.chord(1, 1);

        // Status ska fortfarande vara Won och brädet oförändrat
        QCOMPARE(engine.status(), GameStatus::Won);
        // Jämför full snapshot — inga förändringar ska ha skett
        QCOMPARE(static_cast<int>(engine.board().mineCount()),
                 static_cast<int>(boardBefore.mineCount()));
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                QCOMPARE(static_cast<int>(engine.board().at(c, r).state),
                         static_cast<int>(boardBefore.at(c, r).state));
                QCOMPARE(engine.board().at(c, r).mine, boardBefore.at(c, r).mine);
            }
        }
    }

    // ---- chord ----

    void chord_opensNeighbors_whenFlagsMatch() {
        // Använd 5x5-bräda där vi kan kontrollera scenen.
        Difficulty d = Difficulty{5, 5, 4};
        SeqRng rng({42, 43, 44, 45, 46, 47, 48, 49, 50, 51});
        GameEngine engine(rng);
        engine.newGame(d);
        engine.reveal(2, 2);  // center, undvik kantproblem
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Hitta en Open-cell med adjacent > 0
        bool found = false;
        int chordCol = -1, chordRow = -1;
        for (int r = 0; r < 5; ++r) {
            if (found) break;
            for (int c = 0; c < 5; ++c) {
                if (engine.board().at(c, r).state == CellState::Revealed &&
                    engine.board().adjacentAt(c, r) > 0) {
                    chordCol = c;
                    chordRow = r;
                    found = true;
                    break;
                }
            }
        }
        QVERIFY(found);

        // Flagga alla minor runt cellen
        auto nbs = engine.board().neighbors(chordCol, chordRow);
        int adj = engine.board().adjacentAt(chordCol, chordRow);
        int flagsBefore = engine.minesRemaining();
        for (auto& nb : nbs) {
            if (engine.board().at(nb.col, nb.row).mine) {
                engine.toggleFlag(nb.col, nb.row);
            }
        }

        // Kontrollera att vi flaggat rätt antal
        int flagsPlaced = flagsBefore - engine.minesRemaining();
        QVERIFY2(flagsPlaced == adj,
                 qPrintable(QString("Placed %1 flags, expected %2").arg(flagsPlaced).arg(adj)));

        // Kontrollera antal upptäckta säkra celler innan chord
        int revealedBefore = engine.board().revealedSafeCount();

        // Verkställ chord
        bool result = engine.chord(chordCol, chordRow);
        QVERIFY(result);

        // Chorden ska ha öppnat minst EN ny granne
        int revealedAfter = engine.board().revealedSafeCount();
        QVERIFY2(revealedAfter > revealedBefore,
                  qPrintable(QString("Chord revealed %1 new cells, expected >0")
                             .arg(revealedAfter - revealedBefore)));
    }

    void chord_failsWhenFlagsDontMatch() {
        Difficulty d = Difficulty{5, 5, 4};
        SeqRng rng({42, 43, 44, 45, 46, 47, 48, 49, 50, 51});
        GameEngine engine(rng);
        engine.newGame(d);
        engine.reveal(2, 2);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Find a revealed cell with adjacent > 0, don't flag neighbors
        bool found = false;
        for (int r = 0; r < 5; ++r) {
            if (found) break;
            for (int c = 0; c < 5; ++c) {
                if (engine.board().at(c, r).state == CellState::Revealed &&
                    engine.board().adjacentAt(c, r) > 0) {
                    bool result = engine.chord(c, r);
                    QVERIFY(!result);
                    found = true;
                    break;
                }
            }
        }
        QVERIFY(found);
    }

    void chord_failsWhenCellNotRevealed() {
        Difficulty d = Difficulty{9, 9, 10};
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(d);
        engine.reveal(4, 4);

        bool result = engine.chord(0, 0);
        QVERIFY(!result);
    }

    void chord_failsWhenAdjacentZero() {
        Difficulty d = Difficulty{9, 9, 10};
        SeqRng rng({42, 43, 44, 45, 46, 47, 48, 49, 50, 51});
        GameEngine engine(rng);
        engine.newGame(d);
        engine.reveal(4, 4);

        // Find a revealed 0-cell
        bool found = false;
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (engine.board().at(c, r).state == CellState::Revealed &&
                    engine.board().adjacentAt(c, r) == 0) {
                    bool result = engine.chord(c, r);
                    QVERIFY(!result);
                    found = true;
                    goto done;
                }
            }
        }
        done:;
        QVERIFY(found);
    }

    void chord_failsWhenNotPlaying() {
        Difficulty d = Difficulty{9, 9, 10};
        StdRng rng(42);
        GameEngine engine(rng);
        engine.newGame(d);

        bool result = engine.chord(4, 4);
        QVERIFY(!result);
    }

    void chord_withCorrectFlags_revealsSafe() {
        Difficulty d = Difficulty{5, 5, 4};
        SeqRng rng({42, 43, 44, 45, 46, 47, 48, 49, 50, 51});
        GameEngine engine(rng);
        engine.newGame(d);
        engine.reveal(2, 2);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Hitta en öppen cell med adjacent > 0, placera alla flaggor korrekt, verkställ chord
        bool found = false;
        int chordCol = -1, chordRow = -1;
        int adjCount = 0;
        for (int r = 0; r < 5; ++r) {
            if (found) break;
            for (int c = 0; c < 5; ++c) {
                if (engine.board().at(c, r).state == CellState::Revealed &&
                    engine.board().adjacentAt(c, r) > 0) {
                    chordCol = c;
                    chordRow = r;
                    adjCount = engine.board().adjacentAt(c, r);
                    found = true;
                    break;
                }
            }
        }
        QVERIFY(found);

        // Placera alla flaggor korrekt runt cellen
        int flagsBefore = engine.minesRemaining();
        auto nbs = engine.board().neighbors(chordCol, chordRow);
        for (auto& nb : nbs) {
            if (engine.board().at(nb.col, nb.row).mine) {
                engine.toggleFlag(nb.col, nb.row);
            }
        }
        int flagsPlaced = flagsBefore - engine.minesRemaining();
        QCOMPARE(flagsPlaced, adjCount);

        // Kontrollera antal upptäckta säkra celler innan chord
        int revealedBefore = engine.board().revealedSafeCount();

        // Verkställ chord
        bool result = engine.chord(chordCol, chordRow);
        QVERIFY(result);

        // Chorden ska ha öppnat minst EN ny granne
        int revealedAfter = engine.board().revealedSafeCount();
        QVERIFY2(revealedAfter > revealedBefore,
                 qPrintable(QString("Chord: %1→%2 cells, expected increase")
                            .arg(revealedBefore).arg(revealedAfter)));

        // Alla grannar som inte är minor ska vara öppnade
        for (auto& nb : nbs) {
            const Cell& nc = engine.board().at(nb.col, nb.row);
            if (!nc.mine) {
                QCOMPARE(static_cast<int>(nc.state), static_cast<int>(CellState::Revealed));
            }
        }
    }

    // ---- face pressed ----

    void facePressed_getterSetter() {
        StdRng rng(42);
        GameEngine engine(rng);
        QVERIFY(!engine.isFacePressed());
        engine.setFacePressed(true);
        QVERIFY(engine.isFacePressed());
        engine.setFacePressed(false);
        QVERIFY(!engine.isFacePressed());
    }

    // ---- allowQuestionMarks ----

    void allowQuestionMarks_defaultTrue() {
        StdRng rng(42);
        GameEngine engine(rng);
        QVERIFY(engine.allowQuestionMarks());
    }

    void allowQuestionMarks_toggle() {
        StdRng rng(42);
        GameEngine engine(rng);
        engine.setAllowQuestionMarks(false);
        QVERIFY(!engine.allowQuestionMarks());
        engine.setAllowQuestionMarks(true);
        QVERIFY(engine.allowQuestionMarks());
    }

    // ---- large board 64×64 ----

    void large_board_64x64() {
        // 64×64/500 — giltig preset-ekvivalent
        Difficulty d{64, 64, 500};
        QVERIFY(d.isValid());
        SeqRng rng({1, 2, 3, 4, 5, 6, 7, 8, 9, 10});
        GameEngine engine(rng);
        QVERIFY(engine.newGame(d));
        QCOMPARE(engine.board().cols(), 64);
        QCOMPARE(engine.board().rows(), 64);
        QCOMPARE(engine.status(), GameStatus::Ready);

        // Första klick säkert
        engine.reveal(0, 0);
        QCOMPARE(engine.status(), GameStatus::Playing);
        QVERIFY(!engine.board().at(0, 0).mine);

        // Minst 1 cell ska vara avslöjad
        int revealed = 0;
        for (int r = 0; r < engine.board().rows(); ++r)
            for (int c = 0; c < engine.board().cols(); ++c)
                if (engine.board().at(c, r).state == CellState::Revealed) ++revealed;
        QVERIFY2(revealed >= 1,
                 qPrintable(QString("Expected >=1 revealed cell after first click, got %1").arg(revealed)));
    }

    // ---- A1 regression: flag/question does NOT consume first-click protection ----

    void a1_flag_does_not_start_game() {
        StdRng rng(0);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        QCOMPARE(engine.status(), GameStatus::Ready);

        // Flagga (0,0) — ska INTE starta spelet
        engine.toggleFlag(0, 0);
        QCOMPARE(engine.status(), GameStatus::Ready);
        QCOMPARE(engine.elapsedSeconds(), 0);

        // Nu öppna en giltig dold ruta (7,0) — ska starta spelet
        engine.reveal(7, 0);
        QCOMPARE(engine.status(), GameStatus::Playing);
        QVERIFY(engine.elapsedSeconds() >= 0);

        // Verifiera att (7,0) inte är en mina (den är i safe zone)
        QVERIFY(!engine.board().at(7, 0).mine);

        // Bevisa att skyddet inte förbrukats: nytt spel, flagga, sedan reveal(7,0)
        engine.newGame(d);
        engine.toggleFlag(0, 0);
        QCOMPARE(engine.status(), GameStatus::Ready);
        // (0,0) är nu Flagged — reveal(7,0) ska fortfarande starta spelet
        engine.reveal(7, 0);
        QCOMPARE(engine.status(), GameStatus::Playing);
        QCOMPARE(engine.elapsedSeconds(), 0);
        QVERIFY(!engine.board().at(7, 0).mine);
    }

    void a1_question_does_not_start_game() {
        StdRng rng(0);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        QCOMPARE(engine.status(), GameStatus::Ready);

        engine.toggleFlag(0, 0);
        engine.toggleFlag(0, 0);
        QCOMPARE(static_cast<int>(engine.board().at(0, 0).state),
                 static_cast<int>(CellState::Question));

        QCOMPARE(engine.status(), GameStatus::Ready);
        QCOMPARE(engine.elapsedSeconds(), 0);

        engine.reveal(7, 0);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Bevisa att skyddet inte förbrukats: nytt spel, flagga+fråga, reveal(7,0)
        engine.newGame(d);
        engine.toggleFlag(0, 0);
        engine.toggleFlag(0, 0);
        // (0,0) är nu Question — reveal(7,0) ska fortfarande starta spelet
        engine.reveal(7, 0);
        QCOMPARE(engine.status(), GameStatus::Playing);
        QCOMPARE(engine.elapsedSeconds(), 0);
        QVERIFY(!engine.board().at(7, 0).mine);
    }

    // ---- A2 regression: invalid coordinates are no-op, never crash ----

    void a2_reveal_invalid_coordinates() {
        StdRng rng(42);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        QCOMPARE(engine.status(), GameStatus::Ready);

        int beforeElapsed = engine.elapsedSeconds();

        // These should all be no-ops
        engine.reveal(-1, 0);
        QCOMPARE(engine.status(), GameStatus::Ready);
        QCOMPARE(engine.elapsedSeconds(), beforeElapsed);

        engine.reveal(0, -1);
        QCOMPARE(engine.status(), GameStatus::Ready);

        engine.reveal(999, 999);
        QCOMPARE(engine.status(), GameStatus::Ready);

        engine.reveal(-5, -5);
        QCOMPARE(engine.status(), GameStatus::Ready);
    }

    void a2_toggleFlag_invalid_coordinates() {
        StdRng rng(42);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        QCOMPARE(engine.status(), GameStatus::Ready);

        // These should all be no-ops (no crash, no state change)
        QCOMPARE(engine.toggleFlag(-1, 0), false);
        QCOMPARE(engine.status(), GameStatus::Ready);
        QCOMPARE(engine.minesRemaining(), 10);

        QCOMPARE(engine.toggleFlag(0, -1), false);
        QCOMPARE(engine.toggleFlag(999, 999), false);
        QCOMPARE(engine.toggleFlag(-5, -5), false);
    }

    void a2_chord_invalid_coordinates() {
        StdRng rng(42);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        engine.reveal(4, 4);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // chord on invalid coords should return false without side effects
        int beforeMines = engine.minesRemaining();
        int beforeElapsed = engine.elapsedSeconds();
        QCOMPARE(engine.chord(-1, -1), false);
        QCOMPARE(engine.chord(-1, -1), false);
        QCOMPARE(engine.status(), GameStatus::Playing);
        QCOMPARE(engine.minesRemaining(), beforeMines);
        QCOMPARE(engine.elapsedSeconds(), beforeElapsed);
    }

    // ---- A3 regression: adjacent computed for mine cells ----

    void a3_adjacent_for_mine_cells() {
        SeqRng rng({42, 43, 44, 45, 46, 47, 48, 49, 50, 51});
        Board b;
        b.reset(9, 9, 10);
        b.placeMines(rng, 4, 4);

        // Count mines with adjacent==0 — should be 0 (naive counting says all mines have at least 1 neighbor)
        int minesWithZeroAdjacent = 0;
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (b.at(c, r).mine && b.at(c, r).adjacent == 0) {
                    // Check with naive counter
                    int naive = 0;
                    for (int dr = -1; dr <= 1; ++dr) {
                        for (int dc = -1; dc <= 1; ++dc) {
                            if (dr == 0 && dc == 0) continue;
                            int nc = c + dc, nr = r + dr;
                            if (nc >= 0 && nc < 9 && nr >= 0 && nr < 9 && b.at(nc, nr).mine) {
                                ++naive;
                            }
                        }
                    }
                    if (naive > 0) {
                        ++minesWithZeroAdjacent;
                    }
                }
            }
        }
        QCOMPARE(minesWithZeroAdjacent, 0);
    }
};

// Custom main: TestEnvironment setup before any Qt singleton.
static int tests_main(int argc, char** argv) {
    TestEnvironment::setup();
    QCoreApplication app(argc, argv);
    return QTest::qExec(new TestEngine, argc, argv);
}
int main(int argc, char** argv) { return tests_main(argc, argv); }
#include "test_engine.moc"
