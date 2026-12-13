#pragma once

#include <QWidget>
#include <QTimer>
#include <QElapsedTimer>
#include <QPoint>
#include <QVector>
#include <QMenu>
#include <QAction>
#include <QImage>
#include "Difficulty.h"
#include "GameEngine.h"
#include "Settings.h"
#include "GameRenderer.h"
#include "LanguageManager.h"
#include "InputMapping.h"

class QMouseEvent;
class QKeyEvent;

class CustomDialog;

// Test access
class TestUI;
class TestFixes;

class MainWindow : public QWidget {
    Q_OBJECT
    friend class TestUI;
    friend class TestFixes;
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
    void onScaleChange(int idx);  // idx 0=1x, 1=1.5x, 2=2x, 3=2.5x, 4=3x
    void onLanguageChange();      // switch language
    void reconcileResize();       // deferred resize reconciliation (A)

private:
    void setupMenus();
    void updateDifficultyRadioButtons();
    void applyPopupStyle(double scale);
    void rebuildMenus();           // rebuild all menu text for language

    // Meny
    void openGameMenu();
    void openHelpMenu();

    // Compute exact popup anchor in logical widget coords (member, not const).
    // explicitDpr > 0 forces rebuild with given DPR (used by tests).
    QPoint menuAnchor(int srcCol, int srcRow, qreal explicitDpr = 0);

    // Final menu rects — strips mnemonics, uses currentScale_.
    // ALL paint/hittest/open paths MUST use this ONE helper.
    Theme::MenuRects finalMenuRects() const;

    // Bästa tider — hjälpfunktion för showBestTimes.
    QString bestTimesText() const;
    bool bestTimesHasPresets() const;  // true if storage has any preset keys

    // Ritning
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;  // Item A: resize reconciliation
    void moveEvent(QMoveEvent*) override;        // detect screen change

    // Mus- och tangentbordshändelser
    void mousePressEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    void focusOutEvent(QFocusEvent*) override;

    // Interaktionsmetoder
    void syncGameClockAndOutcome();
    void onLeftDown(int col, int row);
    void onLeftUp(int col, int row, bool pressedInside);
    void onRightDown(int col, int row);
    void onRightUp();
    void handleChordPreview(int col, int row);
    void onChord(int col, int row);

    // Layouthjälp
    int clientW() const;
    int clientH() const;
    void applyDifficultySize();
    void setDesiredClientSize(int w, int h);
    int boardInnerX() const { return Theme::BOARD_INNER_X; }
    int boardInnerY() const { return Theme::BOARD_INNER_Y; }
    Theme::TopPanelLayout topPanelLayout() const;
    int colRowFromPoint(QPoint pt, int& outCol, int& outRow) const;
    bool isOnSmiley(QPoint pos) const;
    bool isOnMenuBar(QPointF pos) const;
    int menuBarHitTest(QPointF pos) const;  // returns 0=Game, 1=Help, -1=none

    // Fönsterstorlek med scale
    QSize scaledSize() const;

    // Konvertera ev->position() QPointF → logisk position.
    // DPR defaults to devicePixelRatioF() but is explicit for tests.
    QPoint logicalPos(QPointF pos, qreal dpr = -1.0) const;

    // Raster helpers (no cache — always renders fresh)
    QSize logicalClientSize() const;
    QImage renderCanonical() const;
    QImage buildPresentation() const;

    GameEngine& engine_;
    Settings& settings_;
    QTimer* timer_;

    // Timer för verklig förfluten tid
    QElapsedTimer playClock_;
    int baseSeconds_ = 0;
    bool bestTimeRecorded_ = false;

    // Menyer
    QMenu* gameMenu_ = nullptr;
    QMenu* helpMenu_ = nullptr;
    QAction* radioBeginner_ = nullptr;
    QAction* radioIntermediate_ = nullptr;
    QAction* radioExpert_ = nullptr;
    QAction* actionMarks_ = nullptr;
    CustomDialog* customDialog_ = nullptr;

    // Language
    QAction* langEnAction_ = nullptr;
    QAction* langSvAction_ = nullptr;
    QMenu* langMenu_ = nullptr;

    // Scale
    QAction* scaleActions_[5] = {};
    double currentScale_ = 1.0;

    // Öppen meny (0=Game, 1=Help)
    int openMenu_ = -1;

    // Musstate
    struct MouseState {
        bool leftDown = false;
        bool rightDown = false;
        int previewCol = -1;
        int previewRow = -1;
        bool chordActive = false;
        bool smileyDown = false;
        QPoint smileyPressPos;
        bool midButtonDown = false;
        int midButtonCol = -1;
        int midButtonRow = -1;
    } mouse_;

    // Tastaturfokus
    QPoint focusPos_;
    bool focusVisible_ = false;

    // Chord-preview-rutor
    QVector<QPoint> chordPreviewCells_;

    // === Item A: Resize reconciliation ===
    // _desiredClientSize stores the FINAL SCALED LOGICAL target (already
    // multiplied by currentScale_).  Only a genuinely new target resets the
    // retry budget.  The counter is never reset on success or on mismatch.
    QSize _desiredClientSize;
    int _resizeRetryCount = 0;
    QTimer _reconcileTimer;
    bool _reconcileQueued = false;

    // === DPR-aware input LUT cache (keyed by source/physical/DPR sizes) ===
    // mutable: byggda om av const logicalPos() (cache, inte tillstånd).
    mutable QSize _lutKey;              // {logicalW, physW} where physW = qRound(logW*scale*dpr)
    mutable QSize _lutKeyH;             // {logicalH, physH} — height dimension key
    mutable qreal _lutDpr = 0;          // DPR used to build current LUT
    mutable std::vector<int> _xMap;     // physW -> source
    mutable std::vector<int> _yMap;     // physH -> source

    // === DPR tracking for move event ===
    qreal _lastDpr = 0;

    // === LUT cache rebuild helper (member for access) ===
    bool rebuildLutCache(qreal explicitDpr = 0) const;

    // === Presentation buffer (scaled to physical DPR) ===
    QImage _presentationBuffer;
};
