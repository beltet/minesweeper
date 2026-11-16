#pragma once

#include <QWidget>
#include <QTimer>
#include <QPoint>
#include <QVector>
#include "Difficulty.h"
#include "GameEngine.h"
#include "Settings.h"
#include "GameRenderer.h"

class QMouseEvent;
class QKeyEvent;
class QMenu;
class QAction;

class CustomDialog;

class MainWindow : public QWidget {
    Q_OBJECT
public:
    MainWindow(GameEngine& engine, Settings& settings, QWidget* parent = nullptr);

private slots:
    void newGame();
    void newGameBeginner();
    void newGameIntermediate();
    void newGameExpert();
    void newGameCustom();
    void toggleMarks(bool checked);
    void showBestTimes();
    void showAbout();

private:
    void setupMenus();
    void updateDifficultyRadioButtons();

    // Meny
    void openGameMenu();
    void openHelpMenu();

    // Ritning
    void paintEvent(QPaintEvent*) override;

    // Mus- och tangentbordshändelser
    void mousePressEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void keyPressEvent(QKeyEvent*) override;

    // Interaktionsmetoder
    void onLeftDown(int col, int row);
    void onLeftUp(int col, int row, bool pressedInside);
    void onRightDown(int col, int row);
    void onRightUp();
    void handleChordPreview(int col, int row);
    void onChord(int col, int row);

    // Layouthjälp
    int clientW() const;
    int clientH() const;
    int boardInnerX() const { return BOARD_INNER_X; }
    int boardInnerY() const { return BOARD_INNER_Y; }
    Theme::TopPanelLayout topPanelLayout() const;
    int colRowFromPoint(QPoint pt, int& outCol, int& outRow) const;
    bool isOnSmiley(QPoint pos) const;
    bool isOnMenuBar(QPoint pos) const;
    int menuBarHitTest(QPoint pos) const;  // returns 0=Game, 1=Help, -1=none

    // Konstanter (utan Theme-inkludering i header)
    static constexpr int BOARD_INNER_X = 10;
    static constexpr int BOARD_INNER_Y = 69;

    GameEngine& engine_;
    Settings& settings_;
    QTimer* timer_;

    // Menyer
    QMenu* gameMenu_ = nullptr;
    QMenu* helpMenu_ = nullptr;
    QAction* radioBeginner_ = nullptr;
    QAction* radioIntermediate_ = nullptr;
    QAction* radioExpert_ = nullptr;
    QAction* actionMarks_ = nullptr;
    CustomDialog* customDialog_ = nullptr;
    QMenu* activeMenu_ = nullptr;

    // Öppen meny (0=Game, 1=Help) — används för upphöjd menytext
    int openMenu_ = -1;

    // Musstate
    struct MouseState {
        bool leftDown = false;
        bool rightDown = false;
        int previewCol = -1;
        int previewRow = -1;
        bool chordActive = false;
        QPoint globalStart;
        bool validGesture = false;
        bool smileyDown = false;
        QPoint smileyPressPos;     // för att kontrollera släpp inom smiley
        bool midButtonDown = false; // mittenknapp nedtryckt (för chord)
        int midButtonCol = -1;
        int midButtonRow = -1;
    } mouse_;

    // Tastaturfokus
    QPoint focusPos_;
    bool focusVisible_ = false;

    // Chord-preview-rutor
    QVector<QPoint> chordPreviewCells_;
};
