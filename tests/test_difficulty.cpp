#include <QtTest/QtTest>
#include "Difficulty.h"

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
        Difficulty d{31, 9, 10};
        QVERIFY(!d.isValid());
    }

    void isValid_rejectsTooSmallRows() {
        Difficulty d1{9, 8, 10};
        QVERIFY(!d1.isValid());
        Difficulty d2{9, 0, 10};
        QVERIFY(!d2.isValid());
    }

    void isValid_rejectsTooLargeRows() {
        Difficulty d{9, 25, 10};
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

QTEST_MAIN(TestDifficulty)
#include "test_difficulty.moc"
