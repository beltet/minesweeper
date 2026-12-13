#include <QtTest/QtTest>
#include "Difficulty.h"
#include "../Tests/TestEnvironment.h"

class TestDifficulty : public QObject {
    Q_OBJECT
private slots:
    void beginner() {
        Difficulty d = Difficulty::beginner();
        QCOMPARE(d.cols, 9);
        QCOMPARE(d.rows, 9);
        QCOMPARE(d.mines, 10);
        QVERIFY(d.isValid());
    }

    void intermediate() {
        Difficulty d = Difficulty::intermediate();
        QCOMPARE(d.cols, 16);
        QCOMPARE(d.rows, 16);
        QCOMPARE(d.mines, 40);
        QVERIFY(d.isValid());
    }

    void expert() {
        Difficulty d = Difficulty::expert();
        QCOMPARE(d.cols, 30);
        QCOMPARE(d.rows, 16);
        QCOMPARE(d.mines, 99);
        QVERIFY(d.isValid());
    }

    void isValid_acceptsValid() {
        Difficulty d1{9, 9, 1};
        QVERIFY(d1.isValid());
        Difficulty d2{30, 24, 1};
        QVERIFY(d2.isValid());
        Difficulty d3{9, 9, 9*9-9};
        QVERIFY(d3.isValid());
    }

    void isValid_rejectsZeroMines() {
        Difficulty d{9, 9, 0};
        QVERIFY(!d.isValid());
    }

    void isValid_rejectsTooManyMines() {
        Difficulty d1{9, 9, 73};
        QVERIFY(!d1.isValid());
        Difficulty d2{9, 9, 81};
        QVERIFY(!d2.isValid());
    }

    void isValid_rejectsTooSmallCols() {
        Difficulty d1{8, 9, 10};
        QVERIFY(!d1.isValid());
        Difficulty d2{0, 9, 10};
        QVERIFY(!d2.isValid());
    }

    void isValid_rejectsTooLargeCols() {
        Difficulty d{65, 9, 10};
        QVERIFY(!d.isValid());
    }

    void isValid_rejectsTooSmallRows() {
        Difficulty d1{9, 8, 10};
        QVERIFY(!d1.isValid());
        Difficulty d2{9, 0, 10};
        QVERIFY(!d2.isValid());
    }

    void isValid_rejectsTooLargeRows() {
        Difficulty d{9, 65, 10};
        QVERIFY(!d.isValid());
    }

    void isValid_accepts64x64() {
        // 64×64/500 — giltig
        Difficulty d1{64, 64, 500};
        QVERIFY(d1.isValid());
        // 64×64/4087 (max mines = 64*64-9) — giltig
        Difficulty d2{64, 64, 4087};
        QVERIFY(d2.isValid());
    }

    void isValid_rejects65Cols() {
        Difficulty d{65, 9, 10};
        QVERIFY(!d.isValid());
    }

    void isValid_rejects8Rows() {
        Difficulty d{9, 8, 10};
        QVERIFY(!d.isValid());
    }

    void isValid_rejectsTooManyMines64x64() {
        // 64×64/4088 > 64*64-9 = 4087 — ogiltig
        Difficulty d{64, 64, 4088};
        QVERIFY(!d.isValid());
    }

    void equality() {
        Difficulty d1{9, 9, 10};
        Difficulty d2{9, 9, 10};
        QVERIFY(d1 == d2);
        Difficulty d3{16, 16, 40};
        QVERIFY(d1 != d3);
    }
};

// Custom main: TestEnvironment setup before any Qt singleton.
// Core tests don't need QApplication — just QCoreApplication for QSettings isolation.
static int tests_main(int argc, char** argv) {
    TestEnvironment::setup();
    QCoreApplication app(argc, argv);
    return QTest::qExec(new TestDifficulty, argc, argv);
}
int main(int argc, char** argv) { return tests_main(argc, argv); }
#include "test_difficulty.moc"
