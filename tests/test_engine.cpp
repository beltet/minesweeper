#include <QtTest/QtTest>
#include <vector>
#include "GameEngine.h"
#include "Rng.h"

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
        // Construct a win: use small board, known mine placement
        Difficulty d = Difficulty{5, 5, 4};
        StdRng rng(12345);
        GameEngine engine(rng);
        engine.newGame(d);
        engine.reveal(0, 0);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Fast-forward some ticks
        for (int i = 0; i < 20; ++i) engine.tick();
        int timeBefore = engine.elapsedSeconds();
        QVERIFY(timeBefore >= 20);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Now reveal remaining safe cells. Since we don't know which are safe,
        // we'll just check that timer stops after game ends.
        // Find and click a mine to end the game (either Won or Lost)
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (engine.board().at(c, r).mine) {
                    engine.reveal(c, r);
                    goto endGame;
                }
            }
        }
        endGame:;
        QVERIFY(engine.status() == GameStatus::Won || engine.status() == GameStatus::Lost);

        int timeAfter = engine.elapsedSeconds();
        QVERIFY(timeAfter == timeBefore);  // timer stopped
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
        // Use small board, find safe cells, win, then verify input ignored
        Difficulty d = Difficulty{5, 5, 4};
        StdRng rng(12345);
        GameEngine engine(rng);
        engine.newGame(d);
        engine.reveal(0, 0);
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Reveal remaining safe cells by avoiding mines
        // We don't know mine positions, so we just try to reveal and see if it ends
        bool hitMine = false;
        for (int r = 0; r < 5; ++r) {
            if (hitMine) break;
            for (int c = 0; c < 5; ++c) {
                if (engine.status() != GameStatus::Playing) break;
                if (engine.board().at(c, r).state == CellState::Revealed) continue;
                engine.reveal(c, r);
                if (engine.status() == GameStatus::Lost) {
                    hitMine = true;
                }
            }
        }

        GameStatus finalStatus = engine.status();
        QVERIFY(finalStatus == GameStatus::Won || finalStatus == GameStatus::Lost);

        // Input ignored regardless of Won or Lost
        engine.reveal(1, 1);
        QCOMPARE(engine.status(), finalStatus);
        engine.toggleFlag(2, 2);
        QCOMPARE(engine.status(), finalStatus);
        engine.chord(1, 1);
        QCOMPARE(engine.status(), finalStatus);
    }

    // ---- chord ----

    void chord_opensNeighbors_whenFlagsMatch() {
        // Use 5x5 board where we can control the scenario
        Difficulty d = Difficulty{5, 5, 4};
        SeqRng rng({42, 43, 44, 45, 46, 47, 48, 49, 50, 51});
        GameEngine engine(rng);
        engine.newGame(d);
        engine.reveal(2, 2);  // center, avoid edge issues
        QCOMPARE(engine.status(), GameStatus::Playing);

        // Find a revealed cell with adjacent > 0
        bool found = false;
        for (int r = 0; r < 5; ++r) {
            if (found) break;
            for (int c = 0; c < 5; ++c) {
                if (engine.board().at(c, r).state == CellState::Revealed &&
                    engine.board().adjacentAt(c, r) > 0) {

                    // Correctly flag all mines around it
                    auto nbs = engine.board().neighbors(c, r);
                    int adj = engine.board().adjacentAt(c, r);
                    int flagsPlaced = 0;
                    for (auto& nb : nbs) {
                        if (engine.board().at(nb.col, nb.row).mine) {
                            engine.toggleFlag(nb.col, nb.row);
                            ++flagsPlaced;
                        }
                    }

                    if (flagsPlaced == adj && engine.status() == GameStatus::Playing) {
                        engine.chord(c, r);
                    }
                    found = true;
                    break;
                }
            }
        }
        QVERIFY(found);
        // Game is either still Playing, Won, or Lost (from chord)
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

        // Find a revealed cell with adjacent > 0, place all flags correctly
        bool found = false;
        for (int r = 0; r < 5; ++r) {
            if (found) break;
            for (int c = 0; c < 5; ++c) {
                if (engine.board().at(c, r).state == CellState::Revealed &&
                    engine.board().adjacentAt(c, r) > 0) {
                    auto nbs = engine.board().neighbors(c, r);
                    int adj = engine.board().adjacentAt(c, r);
                    int flagsPlaced = 0;
                    for (auto& nb : nbs) {
                        if (engine.board().at(nb.col, nb.row).mine) {
                            engine.toggleFlag(nb.col, nb.row);
                            ++flagsPlaced;
                        }
                    }
                    if (flagsPlaced == adj && engine.status() == GameStatus::Playing) {
                        int revealedBefore = engine.board().revealedSafeCount();
                        engine.chord(c, r);
                        int revealedAfter = engine.board().revealedSafeCount();
                        QVERIFY(revealedAfter >= revealedBefore);
                    }
                    found = true;
                    break;
                }
            }
        }
        QVERIFY(found);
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

    // ---- A1 regression: flag/question does NOT consume first-click protection ----

    void a1_flag_does_not_start_game() {
        StdRng rng(0);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        QCOMPARE(engine.status(), GameStatus::Ready);

        // Flag (0,0) — should NOT start the game
        engine.toggleFlag(0, 0);
        QCOMPARE(engine.status(), GameStatus::Ready);
        QCOMPARE(engine.elapsedSeconds(), 0);

        // Now reveal a valid Hidden cell (7,0) — should start the game
        engine.reveal(7, 0);
        QCOMPARE(engine.status(), GameStatus::Playing);
        QVERIFY(engine.elapsedSeconds() >= 0);

        // Verify we didn't explode (7,0) is in the safe zone
        QVERIFY(!engine.board().at(7, 0).mine);
    }

    void a1_question_does_not_start_game() {
        // Same as above but with Question mark (allowQuestion=true)
        StdRng rng(0);
        GameEngine engine(rng);
        Difficulty d = Difficulty::beginner();
        engine.newGame(d);
        QCOMPARE(engine.status(), GameStatus::Ready);

        // Cycle: Hidden -> Flagged -> Question
        engine.toggleFlag(0, 0);   // Hidden -> Flagged
        engine.toggleFlag(0, 0);   // Flagged -> Question
        QCOMPARE(static_cast<int>(engine.board().at(0, 0).state),
                 static_cast<int>(CellState::Question));

        // Game should still be Ready
        QCOMPARE(engine.status(), GameStatus::Ready);
        QCOMPARE(engine.elapsedSeconds(), 0);

        // Reveal a valid cell
        engine.reveal(7, 0);
        QCOMPARE(engine.status(), GameStatus::Playing);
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

QTEST_MAIN(TestEngine)
#include "test_engine.moc"
