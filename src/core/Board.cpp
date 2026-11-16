#include "Board.h"
#include "Rng.h"
#include <algorithm>
#include <numeric>
#include <cassert>
#include <cmath>

void Board::reset(int cols, int rows, int mines) {
    // Skydda mot overflow i cols*rows (kan ske med trasiga QSettings-värden).
    if (cols < 0 || rows < 0 || mines < 0) {
        cols_ = rows_ = mines_ = 0;
        cells_.clear();
        return;
    }
    // Kolla overflow: cols * rows <= INT_MAX och <= 900 (max 30*24).
    static constexpr int MAX_AREA = 900;  // 30 × 24
    if (static_cast<long long>(cols) * rows > MAX_AREA) {
        cols_ = rows_ = mines_ = 0;
        cells_.clear();
        return;
    }
    cols_ = cols;
    rows_ = rows;
    mines_ = mines;
    cells_.resize(cols_ * rows_);
    for (auto& c : cells_) {
        c = Cell{};
    }
}

void Board::placeMines(Rng& rng, int safeCol, int safeRow) {
    assert(mines_ >= 0 && mines_ <= cols_ * rows_);

    // Determine protected cells (safe cell + 8 neighbours).
    // If not enough unprotected cells remain, protect only (safeCol,safeRow).
    std::vector<bool> protected_(cols_ * rows_, false);
    protected_[safeRow * cols_ + safeCol] = true;  // always protect center

    {
        std::vector<bool> fullProt(cols_ * rows_, false);
        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -1; dc <= 1; ++dc) {
                int sc = safeCol + dc;
                int sr = safeRow + dr;
                if (inBounds(sc, sr)) {
                    fullProt[sr * cols_ + sc] = true;
                }
            }
        }
        int unprotected = 0;
        for (int i = 0; i < static_cast<int>(cells_.size()); ++i) {
            if (!fullProt[i]) ++unprotected;
        }
        if (unprotected >= mines_) {
            protected_ = std::move(fullProt);
        }
    }

    // Count unprotected cells
    int unprotectedCount = 0;
    for (int i = 0; i < static_cast<int>(cells_.size()); ++i) {
        if (!protected_[i]) ++unprotectedCount;
    }

    int toPlace = std::min(mines_, unprotectedCount);

    // Build list of unprotected indices
    std::vector<int> candidates;
    candidates.reserve(unprotectedCount);
    for (int i = 0; i < static_cast<int>(cells_.size()); ++i) {
        if (!protected_[i]) candidates.push_back(i);
    }

    // Fisher-Yates partial shuffle and pick first toPlace
    for (int i = 0; i < toPlace && i < static_cast<int>(candidates.size()); ++i) {
        int j = rng.uniform(static_cast<int>(candidates.size()) - i) + i;
        std::swap(candidates[i], candidates[j]);
    }

    // Mark mines
    for (int k = 0; k < toPlace; ++k) {
        cells_[candidates[k]].mine = true;
    }

    // Compute adjacent counts for EVERY cell (including mines).
    // Board.h says "Computes adjacent for every cell".
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            int count = 0;
            for (int dr = -1; dr <= 1; ++dr) {
                for (int dc = -1; dc <= 1; ++dc) {
                    if (dr == 0 && dc == 0) continue;
                    int nc = c + dc;
                    int nr = r + dr;
                    if (inBounds(nc, nr) && cells_[nr * cols_ + nc].mine) {
                        ++count;
                    }
                }
            }
            cells_[r * cols_ + c].adjacent = static_cast<std::uint8_t>(count);
        }
    }
}

int Board::cols() const { return cols_; }
int Board::rows() const { return rows_; }
int Board::mineCount() const { return mines_; }

bool Board::inBounds(int col, int row) const {
    return col >= 0 && col < cols_ && row >= 0 && row < rows_;
}

const Cell& Board::at(int col, int row) const {
    return cells_[row * cols_ + col];
}

std::uint8_t Board::adjacentAt(int col, int row) const {
    return at(col, row).adjacent;
}

std::vector<Pos> Board::neighbors(int col, int row) const {
    std::vector<Pos> result;
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            int nc = col + dc;
            int nr = row + dr;
            if (inBounds(nc, nr)) {
                result.push_back({nc, nr});
            }
        }
    }
    return result;
}

bool Board::shouldSkipReveal(const Cell& c) const {
    return c.state == CellState::Flagged || c.state == CellState::Question;
}

std::vector<Pos> Board::reveal(int col, int row) {
    std::vector<Pos> changed;
    if (!inBounds(col, row)) return changed;

    const Cell& cell = at(col, row);
    if (cell.state == CellState::Revealed || shouldSkipReveal(cell)) {
        return changed;
    }

    floodReveal(col, row, changed);
    return changed;
}

void Board::floodReveal(int col, int row, std::vector<Pos>& out) {
    // BFS
    std::vector<Pos> queue;
    queue.push_back({col, row});

    std::vector<bool> visited(cols_ * rows_, false);

    while (!queue.empty()) {
        Pos cur = queue.back();
        queue.pop_back();

        int idx = cur.row * cols_ + cur.col;
        if (visited[idx]) continue;
        visited[idx] = true;

        Cell& c = cells_[idx];
        if (shouldSkipReveal(c)) continue;
        if (c.state == CellState::Revealed) continue;

        c.state = CellState::Revealed;

        if (c.mine) {
            c.exploded = true;
        }

        out.push_back(cur);

        if (!c.mine && c.adjacent == 0) {
            // Expand to neighbours
            auto nbs = neighbors(cur.col, cur.row);
            for (auto& nb : nbs) {
                int nidx = nb.row * cols_ + nb.col;
                if (!visited[nidx] && cells_[nidx].state != CellState::Flagged
                    && cells_[nidx].state != CellState::Question) {
                    queue.push_back(nb);
                }
            }
        }
    }
}

bool Board::toggleFlag(int col, int row, bool allowQuestion) {
    if (!inBounds(col, row)) return false;
    Cell& c = cells_[row * cols_ + col];

    switch (c.state) {
        case CellState::Hidden:
            c.state = CellState::Flagged;
            return true;
        case CellState::Flagged:
            if (allowQuestion) {
                c.state = CellState::Question;
            } else {
                c.state = CellState::Hidden;
            }
            return true;
        case CellState::Question:
            c.state = CellState::Hidden;
            return true;
        case CellState::Revealed:
            return false;
    }
    return false;
}

bool Board::hasFlag(int col, int row) const {
    if (!inBounds(col, row)) return false;
    const Cell& c = at(col, row);
    return c.state == CellState::Flagged;
}

int Board::flagCount() const {
    int count = 0;
    for (const auto& c : cells_) {
        if (c.state == CellState::Flagged) ++count;
    }
    return count;
}

int Board::revealedSafeCount() const {
    int count = 0;
    for (const auto& c : cells_) {
        if (c.state == CellState::Revealed && !c.mine) ++count;
    }
    return count;
}

int Board::safeCellCount() const {
    return cols_ * rows_ - mines_;
}

void Board::revealAllMines() {
    for (auto& c : cells_) {
        if (c.mine && !c.exploded) {
            c.state = CellState::Revealed;
            c.exploded = false;  // only the clicked mine is exploded
        }
    }
}

void Board::flagAllMines() {
    for (auto& c : cells_) {
        if (c.mine && c.state != CellState::Revealed) {
            c.state = CellState::Flagged;
        }
    }
}
