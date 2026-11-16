#pragma once

#include <cstdint>
#include <vector>

struct Pos {
    int col = 0;
    int row = 0;
    bool operator<(const Pos& o) const { return row < o.row || (row == o.row && col < o.col); }
};

enum class CellState : std::uint8_t { Hidden, Revealed, Flagged, Question };

struct Cell {
    bool mine = false;
    bool exploded = false;
    std::uint8_t adjacent = 0;  // 0..8
    CellState state = CellState::Hidden;
};

class Rng;  // forward, defined in Rng.h — included by callers

class Board {
public:
    static bool supports(int cols, int rows, int mines);

    void reset(int cols, int rows, int mines);

    /**
     * Places mineCount() mines randomly.
     * Never on (safeCol, safeRow) or its 8 neighbours.
     * If not enough free cells, protect only (safeCol, safeRow).
     * Computes adjacent for every cell. Called once per game.
     */
    void placeMines(Rng& rng, int safeCol, int safeRow);

    int cols() const;
    int rows() const;
    int mineCount() const;
    bool inBounds(int col, int row) const;

    const Cell& at(int col, int row) const;   // precondition: inBounds
    std::uint8_t adjacentAt(int col, int row) const;
    std::vector<Pos> neighbors(int col, int row) const;

    /**
     * Reveals (col,row). Flood-fills when adjacent==0.
     * Skips Flagged/Question cells.
     * Returns all cells whose state changed to Revealed.
     */
    std::vector<Pos> reveal(int col, int row);

    /**
     * Cycles: Hidden -> Flagged -> Hidden, or
     *          Hidden -> Flagged -> Question -> Hidden (if allowQuestion).
     * Does nothing on Revealed. Returns true if state changed.
     */
    bool toggleFlag(int col, int row, bool allowQuestion);

    bool hasFlag(int col, int row) const;
    int flagCount() const;
    int revealedSafeCount() const;   // revealed cells that are not mines
    int safeCellCount() const;       // cols*rows - mineCount

    void revealAllMines();           // reveal all mines (exploded flag preserved)
    void flagAllMines();             // flag all unrevealed mines (win)

private:
    int cols_ = 0;
    int rows_ = 0;
    int mines_ = 0;
    std::vector<Cell> cells_;        // 1D: index = row * cols_ + col

    void floodReveal(int col, int row, std::vector<Pos>& out);
    bool shouldSkipReveal(const Cell& c) const;
};
