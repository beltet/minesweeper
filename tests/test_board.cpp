#include <QtTest/QtTest>
#include <vector>
#include <set>
#include "Board.h"
#include "Rng.h"
#include "../Tests/TestEnvironment.h"

// Naive miner counter for verification
static int naiveAdjacentCount(const std::vector<Cell>& cells, int cols, int rows, int col, int row) {
    int count = 0;
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            int nc = col + dc;
            int nr = row + dr;
            if (nc >= 0 && nc < cols && nr >= 0 && nr < rows) {
                if (cells[nr * cols + nc].mine) ++count;
            }
        }
    }
    return count;
}

class TestBoard : public QObject {
    Q_OBJECT
private slots:
    // ---- placeMines ----

    void placeMines_count() {
        SeqRng rng({0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
        Board b;
        b.reset(9, 9, 10);
        b.placeMines(rng, 4, 4);

        // Räkna minor genom att iterera at().mine, inte från mineCount().
        int mineCountIterated = 0;
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (b.at(c, r).mine) ++mineCountIterated;
            }
        }
        QCOMPARE(mineCountIterated, 10);
    }

    void placeMines_noMineInSafeZone() {
        SeqRng rng({0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
        Board b;
        b.reset(9, 9, 10);
        b.placeMines(rng, 0, 0);

        for (int r = 0; r < 2; ++r) {
            for (int c = 0; c < 2; ++c) {
                QVERIFY(!b.at(c, r).mine);
            }
        }
    }

    void placeMines_adjacentCorrect() {
        SeqRng rng({42, 43, 44, 45, 46, 47, 48, 49, 50, 51});
        Board b;
        b.reset(9, 9, 10);
        b.placeMines(rng, 4, 4);

        std::vector<Cell> cellCopy(81);
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                cellCopy[r * 9 + c] = b.at(c, r);
            }
        }

        // Kontrollera adjacent för ALLA celler (inklusive minor).
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                int expected = naiveAdjacentCount(cellCopy, 9, 9, c, r);
                QCOMPARE(static_cast<int>(b.adjacentAt(c, r)), expected);
            }
        }
    }

    // ---- reveal ----

    void reveal_changesStateToRevealed() {
        SeqRng rng({42, 43, 44, 45, 46, 47, 48, 49, 50, 51});
        Board b;
        b.reset(9, 9, 10);
        b.placeMines(rng, 0, 0);

        auto changed = b.reveal(0, 0);
        QVERIFY(!changed.empty());
        for (auto& p : changed) {
            QCOMPARE(static_cast<int>(b.at(p.col, p.row).state),
                     static_cast<int>(CellState::Revealed));
        }
    }
    void reveal_skipsFlagged() {
        SeqRng rng({0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
        Board b;
        b.reset(3, 3, 1);
        b.placeMines(rng, 1, 1);

        b.toggleFlag(0, 0, true);
        QVERIFY(b.hasFlag(0, 0));

        b.reveal(1, 1);
        QCOMPARE(static_cast<int>(b.at(0, 0).state), static_cast<int>(CellState::Flagged));
    }

    void reveal_skipsQuestion() {
        SeqRng rng({0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
        Board b;
        b.reset(3, 3, 1);
        b.placeMines(rng, 1, 1);

        b.toggleFlag(0, 0, true);   // Hidden -> Flagged
        b.toggleFlag(0, 0, true);   // Flagged -> Question
        QCOMPARE(static_cast<int>(b.at(0, 0).state), static_cast<int>(CellState::Question));

        b.reveal(1, 1);
        QCOMPARE(static_cast<int>(b.at(0, 0).state), static_cast<int>(CellState::Question));
    }

    // ---- toggleFlag ----

    void toggleFlag_hiddenToFlagged() {
        Board b;
        b.reset(3, 3, 1);
        QVERIFY(b.toggleFlag(0, 0, true));
        QVERIFY(b.hasFlag(0, 0));
        QCOMPARE(static_cast<int>(b.at(0, 0).state), static_cast<int>(CellState::Flagged));
    }

    void toggleFlag_flaggedToHidden_noQuestion() {
        Board b;
        b.reset(3, 3, 1);
        b.toggleFlag(0, 0, false);   // Hidden -> Flagged
        b.toggleFlag(0, 0, false);   // Flagged -> Hidden
        QCOMPARE(static_cast<int>(b.at(0, 0).state), static_cast<int>(CellState::Hidden));
    }

    void toggleFlag_flaggedToQuestion_withQuestion() {
        Board b;
        b.reset(3, 3, 1);
        b.toggleFlag(0, 0, true);    // Hidden -> Flagged
        b.toggleFlag(0, 0, true);    // Flagged -> Question
        QCOMPARE(static_cast<int>(b.at(0, 0).state), static_cast<int>(CellState::Question));
    }

    void toggleFlag_questionToHidden() {
        Board b;
        b.reset(3, 3, 1);
        b.toggleFlag(0, 0, true);    // Hidden -> Flagged
        b.toggleFlag(0, 0, true);    // Flagged -> Question
        b.toggleFlag(0, 0, true);    // Question -> Hidden
        QCOMPARE(static_cast<int>(b.at(0, 0).state), static_cast<int>(CellState::Hidden));
    }

    void toggleFlag_revealedIgnored() {
        Board b;
        b.reset(3, 3, 1);
        b.reveal(1, 1);
        QVERIFY(!b.toggleFlag(1, 1, true));
        QCOMPARE(static_cast<int>(b.at(1, 1).state), static_cast<int>(CellState::Revealed));
    }

    void toggleFlag_cycle() {
        Board b;
        b.reset(3, 3, 1);
        b.toggleFlag(0, 0, true);    // Hidden -> Flagged
        QCOMPARE(static_cast<int>(b.at(0, 0).state), static_cast<int>(CellState::Flagged));
        b.toggleFlag(0, 0, true);    // Flagged -> Question
        QCOMPARE(static_cast<int>(b.at(0, 0).state), static_cast<int>(CellState::Question));
        b.toggleFlag(0, 0, true);    // Question -> Hidden
        QCOMPARE(static_cast<int>(b.at(0, 0).state), static_cast<int>(CellState::Hidden));
        b.toggleFlag(0, 0, true);    // Hidden -> Flagged
        QCOMPARE(static_cast<int>(b.at(0, 0).state), static_cast<int>(CellState::Flagged));
    }

    void toggleFlag_noQuestion_cycle() {
        Board b;
        b.reset(3, 3, 1);
        b.toggleFlag(0, 0, false);   // Hidden -> Flagged
        QCOMPARE(static_cast<int>(b.at(0, 0).state), static_cast<int>(CellState::Flagged));
        b.toggleFlag(0, 0, false);   // Flagged -> Hidden
        QCOMPARE(static_cast<int>(b.at(0, 0).state), static_cast<int>(CellState::Hidden));
    }

    // ---- counting ----

    void revealedSafeCount() {
        Board b;
        b.reset(3, 3, 1);
        SeqRng rng({0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
        b.placeMines(rng, 1, 1);

        // (1,1) is in safe zone, so it must not be a mine
        QVERIFY(!b.at(1, 1).mine);

        QCOMPARE(b.revealedSafeCount(), 0);
        b.reveal(1, 1);
        QCOMPARE(b.revealedSafeCount(), 1);
        QVERIFY(b.revealedSafeCount() <= b.safeCellCount());
    }

    void safeCellCount() {
        Board b;
        b.reset(3, 3, 1);
        QCOMPARE(b.safeCellCount(), 8);
        b.reset(5, 5, 10);
        QCOMPARE(b.safeCellCount(), 15);
    }

    void flagCount() {
        Board b;
        b.reset(3, 3, 1);
        QCOMPARE(b.flagCount(), 0);
        b.toggleFlag(0, 0, true);
        QCOMPARE(b.flagCount(), 1);
        b.toggleFlag(1, 0, true);
        QCOMPARE(b.flagCount(), 2);
        b.toggleFlag(0, 0, true);   // Flagged -> Question
        QCOMPARE(b.flagCount(), 1);  // only Flagged counts
    }

    void flagAllMines_wins() {
        Board b;
        b.reset(3, 3, 1);
        SeqRng rng({0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
        b.placeMines(rng, 2, 2);

        // Don't reveal anything yet, just flag all mines
        b.flagAllMines();
        int flaggedMines = 0;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                if (b.at(c, r).mine && b.at(c, r).state == CellState::Flagged) {
                    ++flaggedMines;
                }
            }
        }
        QCOMPARE(flaggedMines, 1);
    }

    void flagAllMines_doesNotTouchRevealed() {
        Board b;
        b.reset(3, 3, 1);
        SeqRng rng({0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
        b.placeMines(rng, 0, 0);

        // (0,0) is not a mine (safe zone)
        QVERIFY(!b.at(0, 0).mine);
        b.reveal(0, 0);

        int revealedBefore = 0;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                if (b.at(c, r).state == CellState::Revealed) ++revealedBefore;
            }
        }

        b.flagAllMines();

        int revealedAfter = 0;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                if (b.at(c, r).state == CellState::Revealed) ++revealedAfter;
            }
        }
        QCOMPARE(revealedBefore, revealedAfter);  // revealed cells unchanged
    }

    void neighbors_count() {
        Board b;
        b.reset(9, 9, 10);

        QCOMPARE(static_cast<int>(b.neighbors(0, 0).size()), 3);
        QCOMPARE(static_cast<int>(b.neighbors(0, 4).size()), 5);
        QCOMPARE(static_cast<int>(b.neighbors(4, 4).size()), 8);
    }

    void inBounds() {
        Board b;
        b.reset(9, 9, 10);
        QVERIFY(b.inBounds(0, 0));
        QVERIFY(b.inBounds(8, 8));
        QVERIFY(!b.inBounds(-1, 0));
        QVERIFY(!b.inBounds(9, 0));
        QVERIFY(!b.inBounds(0, -1));
        QVERIFY(!b.inBounds(0, 9));
    }

    void flood_fill_exact() {
        // F11: Beräkna exakt förväntad mängd med BFS och jämför mängderna exakt.
        // Förväntat: 0-komponent + randceller med tal (adjacent > 0, ej mina)
        SeqRng rng({100, 101, 102, 103, 104, 105, 106, 107, 108, 109});
        Board b;
        b.reset(5, 5, 10);
        b.placeMines(rng, 0, 0);

        auto changed = b.reveal(0, 0);

        if (b.at(0, 0).adjacent == 0) {
            // BFS för att hitta hela 0-komponenten
            std::vector<Pos> queue;
            queue.push_back({0, 0});
            std::vector<bool> visited(5 * 5, false);
            visited[0] = true;
            std::vector<Pos> component;

            while (!queue.empty()) {
                Pos cur = queue.back();
                queue.pop_back();
                component.push_back(cur);

                for (int dr = -1; dr <= 1; ++dr) {
                    for (int dc = -1; dc <= 1; ++dc) {
                        if (dr == 0 && dc == 0) continue;
                        int nc = cur.col + dc;
                        int nr = cur.row + dr;
                        if (nc >= 0 && nc < 5 && nr >= 0 && nr < 5) {
                            int nidx = nr * 5 + nc;
                            if (!visited[nidx] && !b.at(nc, nr).mine && b.at(nc, nr).adjacent == 0) {
                                visited[nidx] = true;
                                queue.push_back({nc, nr});
                            }
                        }
                    }
                }
            }

            // Lägg till randceller (grannar till komponenten med adjacent > 0, ej mina)
            std::set<Pos> expectedSet(component.begin(), component.end());
            for (auto& cp : component) {
                auto nbs = b.neighbors(cp.col, cp.row);
                for (auto& nb : nbs) {
                    const Cell& nc = b.at(nb.col, nb.row);
                    if (!nc.mine && nc.adjacent > 0) {
                        expectedSet.insert({nb.col, nb.row});
                    }
                }
            }

            // Bygg actual mängd från changed
            std::set<Pos> actualSet(changed.begin(), changed.end());

            // Jämför exakt — samma storlek och samma element
            QCOMPARE(static_cast<int>(actualSet.size()), static_cast<int>(expectedSet.size()));
            for (auto& p : expectedSet) {
                QVERIFY(actualSet.count({p.col, p.row}) > 0);
            }
        }
    }
};

// Custom main: TestEnvironment setup before any Qt singleton.
static int tests_main(int argc, char** argv) {
    TestEnvironment::setup();
    QCoreApplication app(argc, argv);
    return QTest::qExec(new TestBoard, argc, argv);
}
int main(int argc, char** argv) { return tests_main(argc, argv); }
#include "test_board.moc"
