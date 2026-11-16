#include "Difficulty.h"

Difficulty Difficulty::beginner() {
    Difficulty d;
    d.cols = 9; d.rows = 9; d.mines = 10;
    return d;
}

Difficulty Difficulty::intermediate() {
    Difficulty d;
    d.cols = 16; d.rows = 16; d.mines = 40;
    return d;
}

Difficulty Difficulty::expert() {
    Difficulty d;
    d.cols = 30; d.rows = 16; d.mines = 99;
    return d;
}

bool Difficulty::isValid() const {
    if (cols < 9 || cols > 30) return false;
    if (rows < 9 || rows > 24) return false;
    if (mines < 1) return false;
    if (mines > cols * rows - 9) return false;
    return true;
}
