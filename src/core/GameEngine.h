#pragma once

#include "Board.h"
#include "Difficulty.h"
#include "Rng.h"
#include <cstdint>

enum class GameStatus { Ready, Playing, Won, Lost };

class GameEngine {
public:
    explicit GameEngine(Rng& rng);

    bool newGame(const Difficulty& d);
    void setAllowQuestionMarks(bool allow);
    bool allowQuestionMarks() const;
    Difficulty difficulty() const;
    const Board& board() const;
    GameStatus status() const;

    void reveal(int col, int row);
    bool toggleFlag(int col, int row);
    bool chord(int col, int row);
    void tick();

    int elapsedSeconds() const;   // clamped 0..999
    void setElapsedSeconds(int seconds);  // clamp 0..999; no-op in Ready; preserved in Won/Lost
    void finalizeElapsed(int seconds);  // clamp 0..999; set even in terminal state (Won/Lost); one-shot per game
    int minesRemaining() const;   // can be negative
    bool isFacePressed() const;
    void setFacePressed(bool pressed);
private:
    void checkWin();

    Rng& rng_;
    Difficulty diff_;
    Board board_;
    GameStatus status_ = GameStatus::Ready;
    bool allowQuestion_ = true;
    int elapsed_ = 0;
    bool facePressed_ = false;
    bool finalizationDone_ = false;  // one-shot guard per game
};
