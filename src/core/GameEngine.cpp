#include "GameEngine.h"
#include <algorithm>
#include <cassert>

GameEngine::GameEngine(Rng& rng)
    : rng_(rng) {}

bool GameEngine::newGame(const Difficulty& d) {
    if (!Board::supports(d.cols, d.rows, d.mines)) {
        return false;
    }
    diff_ = d;
    board_.reset(d.cols, d.rows, d.mines);
    status_ = GameStatus::Ready;
    elapsed_ = 0;
    facePressed_ = false;
    finalizationDone_ = false;  // reset one-shot guard
    return true;
}

void GameEngine::setAllowQuestionMarks(bool allow) {
    allowQuestion_ = allow;
}

bool GameEngine::allowQuestionMarks() const {
    return allowQuestion_;
}

Difficulty GameEngine::difficulty() const {
    return diff_;
}

const Board& GameEngine::board() const {
    return board_;
}

GameStatus GameEngine::status() const {
    return status_;
}

void GameEngine::reveal(int col, int row) {
    if (status_ == GameStatus::Won || status_ == GameStatus::Lost) return;

    // Bounds check BEFORE placing mines — ogiltig koordinat är no-op.
    if (!board_.inBounds(col, row)) return;

    // Only start the game and place mines on a valid Hidden cell.
    // Flagged/Question cells must not consume first-click protection.
    if (status_ == GameStatus::Ready) {
        const Cell& cell = board_.at(col, row);
        if (cell.state != CellState::Hidden) return;  // flag/question — no-op

        board_.placeMines(rng_, col, row);
        status_ = GameStatus::Playing;
    }

    auto changed = board_.reveal(col, row);
    if (changed.empty()) return;  // already revealed or skipped

    // Check for mine hit (exploded)
    for (auto& p : changed) {
        if (board_.at(p.col, p.row).mine && board_.at(p.col, p.row).exploded) {
            status_ = GameStatus::Lost;
            board_.revealAllMines();
            return;
        }
    }

    // Check win
    checkWin();
}

bool GameEngine::toggleFlag(int col, int row) {
    if (status_ == GameStatus::Won || status_ == GameStatus::Lost) return false;

    // Bounds check — ogiltig koordinat är no-op, aldrig starta spelet.
    if (!board_.inBounds(col, row)) return false;

    bool changed = board_.toggleFlag(col, row, allowQuestion_);
    if (changed && status_ == GameStatus::Playing) {
        checkWin();
    }
    return changed;
}

bool GameEngine::chord(int col, int row) {
    if (status_ != GameStatus::Playing) return false;
    if (!board_.inBounds(col, row)) return false;

    const Cell& cell = board_.at(col, row);
    if (cell.state != CellState::Revealed) return false;
    if (cell.adjacent == 0) return false;

    // Count flags around
    auto nbs = board_.neighbors(col, row);
    int flagCount = 0;
    for (auto& nb : nbs) {
        if (board_.at(nb.col, nb.row).state == CellState::Flagged) {
            ++flagCount;
        }
    }

    if (flagCount != static_cast<int>(cell.adjacent)) return false;

    // Reveal all non-flagged neighbours
    for (auto& nb : nbs) {
        reveal(nb.col, nb.row);
        if (status_ == GameStatus::Lost) return true;
    }

    checkWin();
    return true;
}

void GameEngine::tick() {
    if (status_ != GameStatus::Playing) return;
    if (elapsed_ < 999) {
        ++elapsed_;
    }
}

int GameEngine::elapsedSeconds() const {
    return elapsed_;  // already clamped in tick()
}

void GameEngine::setElapsedSeconds(int seconds) {
    if (status_ == GameStatus::Ready) return;
    if (status_ == GameStatus::Won || status_ == GameStatus::Lost) {
        // Preserve elapsed time in terminal states — ignore external updates
        return;
    }
    elapsed_ = std::clamp(seconds, 0, 999);
}

void GameEngine::finalizeElapsed(int seconds) {
    // Only allow finalization in terminal states (Won/Lost), one-shot per game.
    if (status_ != GameStatus::Won && status_ != GameStatus::Lost) return;
    if (finalizationDone_) return;  // second finalization is ignored
    elapsed_ = std::clamp(seconds, 0, 999);
    finalizationDone_ = true;
}

int GameEngine::minesRemaining() const {
    return diff_.mines - board_.flagCount();
}

bool GameEngine::isFacePressed() const {
    return facePressed_;
}

void GameEngine::setFacePressed(bool pressed) {
    facePressed_ = pressed;
}

void GameEngine::checkWin() {
    if (board_.revealedSafeCount() == board_.safeCellCount()) {
        status_ = GameStatus::Won;
        board_.flagAllMines();
    }
}
