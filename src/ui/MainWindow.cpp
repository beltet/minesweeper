#include "MainWindow.h"
#include "Settings.h"
#include "CustomDialog.h"
#include "Theme.h"
#include "Bevel.h"
#include <QMenu>
#include <QActionGroup>
#include <QMessageBox>
#include <QApplication>
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include "GameEngine.h"

MainWindow::MainWindow(GameEngine& engine, Settings& settings, QWidget* parent)
    : QWidget(parent)
    , engine_(engine)
    , settings_(settings)
    , timer_(new QTimer(this))
{
    setWindowTitle("Minesweeper");
    setFocusPolicy(Qt::StrongFocus);

    timer_->setInterval(1000);
    connect(timer_, &QTimer::timeout, this, [this]() {
        if (engine_.status() == GameStatus::Playing) {
            engine_.tick();
            update();
        }
    });

    setupMenus();
    engine_.setAllowQuestionMarks(settings_.allowQuestionMarks());

    const Difficulty& d = settings_.difficulty();
    resize(16 * d.cols + 20, 16 * d.rows + 79);

    newGame();
    updateDifficultyRadioButtons();
}

void MainWindow::setupMenus() {
    QString menuStyle =
        "QMenu {"
        "  background-color: rgb(192,192,192);"
        "  border: 1px solid rgb(0,0,0);"
        "}"
        "QMenu::item {"
        "  padding: 2px 18px 2px 6px;"
        "  background-color: transparent;"
        "}"
        "QMenu::item:selected {"
        "  background-color: rgb(0,0,128);"
        "  color: rgb(255,255,255);"
        "}"
        "QMenu::separator {"
        "  height: 1px;"
        "  background: rgb(80,80,80);"
        "  margin: 2px 4px;"
        "}";

    gameMenu_ = new QMenu("&Game", this);
    gameMenu_->setStyleSheet(menuStyle);

    {
        QAction* newAction = gameMenu_->addAction("&New");
        newAction->setShortcut(QKeySequence(Qt::Key_F2));
        connect(newAction, &QAction::triggered, this, &MainWindow::newGame);
    }
    gameMenu_->addSeparator();

    QActionGroup* diffGroup = new QActionGroup(this);
    radioBeginner_ = gameMenu_->addAction("&Beginner");
    radioBeginner_->setCheckable(true);
    radioBeginner_->setChecked(true);
    radioBeginner_->setShortcutContext(Qt::WindowShortcut);
    connect(radioBeginner_, &QAction::triggered, this, &MainWindow::newGameBeginner);
    diffGroup->addAction(radioBeginner_);

    radioIntermediate_ = gameMenu_->addAction("&Intermediate");
    radioIntermediate_->setCheckable(true);
    radioIntermediate_->setShortcutContext(Qt::WindowShortcut);
    connect(radioIntermediate_, &QAction::triggered, this, &MainWindow::newGameIntermediate);
    diffGroup->addAction(radioIntermediate_);

    radioExpert_ = gameMenu_->addAction("&Expert");
    radioExpert_->setCheckable(true);
    radioExpert_->setShortcutContext(Qt::WindowShortcut);
    connect(radioExpert_, &QAction::triggered, this, &MainWindow::newGameExpert);
    diffGroup->addAction(radioExpert_);

    {
        QAction* customAction = gameMenu_->addAction("C&ustom...");
        customAction->setShortcutContext(Qt::WindowShortcut);
        connect(customAction, &QAction::triggered, this, &MainWindow::newGameCustom);
    }
    gameMenu_->addSeparator();

    actionMarks_ = gameMenu_->addAction("Ma&rks (?)");
    actionMarks_->setCheckable(true);
    actionMarks_->setChecked(true);
    actionMarks_->setShortcutContext(Qt::WindowShortcut);
    connect(actionMarks_, &QAction::triggered, this, &MainWindow::toggleMarks);

    {
        QAction* bestAction = gameMenu_->addAction("Best &Times...");
        bestAction->setShortcutContext(Qt::WindowShortcut);
        connect(bestAction, &QAction::triggered, this, &MainWindow::showBestTimes);
    }
    gameMenu_->addSeparator();
    {
        QAction* exitAction = gameMenu_->addAction("E&xit");
        exitAction->setShortcutContext(Qt::WindowShortcut);
        connect(exitAction, &QAction::triggered, qApp, &QApplication::quit);
    }

    helpMenu_ = new QMenu("&Help", this);
    helpMenu_->setStyleSheet(menuStyle);
    {
        QAction* aboutAction = helpMenu_->addAction("&About");
        aboutAction->setShortcutContext(Qt::WindowShortcut);
        connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
    }
}

void MainWindow::updateDifficultyRadioButtons() {
    Difficulty d = settings_.difficulty();
    radioBeginner_->setChecked(d.cols == 9 && d.rows == 9);
    radioIntermediate_->setChecked(d.cols == 16 && d.rows == 16);
    radioExpert_->setChecked(d.cols == 30 && d.rows == 16);
}

void MainWindow::newGame() {
    timer_->stop();
    engine_.newGame(settings_.difficulty());
    mouse_ = {};
    chordPreviewCells_.clear();
    openMenu_ = -1;
    update();
}

void MainWindow::newGameBeginner() {
    Difficulty d = Difficulty::beginner();
    settings_.setDifficulty(d);
    newGame();
    updateDifficultyRadioButtons();
    resize(16 * d.cols + 20, 16 * d.rows + 79);
}

void MainWindow::newGameIntermediate() {
    Difficulty d = Difficulty::intermediate();
    settings_.setDifficulty(d);
    newGame();
    updateDifficultyRadioButtons();
    resize(16 * d.cols + 20, 16 * d.rows + 79);
}

void MainWindow::newGameExpert() {
    Difficulty d = Difficulty::expert();
    settings_.setDifficulty(d);
    newGame();
    updateDifficultyRadioButtons();
    resize(16 * d.cols + 20, 16 * d.rows + 79);
}

void MainWindow::newGameCustom() {
    if (!customDialog_) {
        customDialog_ = new CustomDialog(this);
    }
    Difficulty cur = settings_.difficulty();
    customDialog_->setCurrent(cur);
    if (customDialog_->exec() == QDialog::Accepted) {
        Difficulty d = customDialog_->difficulty();
        if (d.isValid()) {
            settings_.setDifficulty(d);
            newGame();
            updateDifficultyRadioButtons();
            resize(16 * d.cols + 20, 16 * d.rows + 79);
        }
    }
}

void MainWindow::toggleMarks() {
    bool v = !actionMarks_->isChecked();
    actionMarks_->setChecked(v);
    settings_.setAllowQuestionMarks(v);
    engine_.setAllowQuestionMarks(v);
}

void MainWindow::showBestTimes() {
    Difficulty d = settings_.difficulty();
    QString best = settings_.bestTime(d.cols, d.rows, d.mines);
    if (best.isEmpty()) {
        QMessageBox::information(this, "Best Times",
            "No best times saved for this level.");
    } else {
        QMessageBox::information(this, "Best Times",
            QString("Best time: %1").arg(best));
    }
}

void MainWindow::showAbout() {
    QMessageBox::about(this, "About Minesweeper",
        "<b>Minesweeper</b><br>"
        "C++20 + Qt6 Widgets<br>"
        "A faithful Linux clone of the classic Windows Minesweeper.<br><br>"
        "Controls:<br>"
        "Left click — Reveal cell<br>"
        "Right click — Toggle flag/question<br>"
        "F2 — New game<br>"
        "Arrow keys — Move focus<br>"
        "Space/Enter — Reveal focused cell<br>"
        "F — Toggle flag on focused cell");
}

// ---- Menyhantering ----

void MainWindow::openGameMenu() {
    openMenu_ = 0;
    if (gameMenu_) {
        gameMenu_->popup(QPoint(0, 19));
    }
}

void MainWindow::openHelpMenu() {
    openMenu_ = 1;
    if (helpMenu_) {
        helpMenu_->popup(QPoint(0, 19));
    }
}

// ---- Layout ----

int MainWindow::clientW() const {
    return 16 * engine_.difficulty().cols + 20;
}

int MainWindow::clientH() const {
    return 16 * engine_.difficulty().rows + 79;
}

int MainWindow::colRowFromPoint(QPoint pt, int& outCol, int& outRow) const {
    int c = boardInnerX();
    int r = boardInnerY();
    int cols = engine_.difficulty().cols;
    int rows = engine_.difficulty().rows;
    int col = (pt.x() - c) / 16;
    int row = (pt.y() - r) / 16;
    if (col >= 0 && col < cols && row >= 0 && row < rows) {
        outCol = col;
        outRow = row;
        return 0;
    }
    return -1;
}

bool MainWindow::isOnSmiley(QPoint pos) const {
    int sx = Theme::SMILEY_X;
    int sy = Theme::SMILEY_Y;
    return pos.x() >= sx && pos.x() < sx + Theme::SMILEY_SIZE &&
           pos.y() >= sy && pos.y() < sy + Theme::SMILEY_SIZE;
}

// ---- Rendering (endast OverlayState → renderGame) ----

void MainWindow::paintEvent(QPaintEvent*) {
    // Bygg OverlayState från widgetens faktiska mus- och fokusstate
    OverlayState ov;
    ov.facePressed = engine_.isFacePressed();
    ov.pressedCol = mouse_.previewCol;
    ov.pressedRow = mouse_.previewRow;

    ov.chordPreview.clear();
    for (auto& cp : chordPreviewCells_) {
        ov.chordPreview.push_back({cp.x(), cp.y()});
    }

    if (focusVisible_ &&
        engine_.status() != GameStatus::Won &&
        engine_.status() != GameStatus::Lost) {
        ov.focusCol = focusPos_.x();
        ov.focusRow = focusPos_.y();
    }

    ov.openMenu = openMenu_;

    QPainter p(this);
    ::renderGame(p, engine_, QSize(clientW(), clientH()), ov);
}

// ---- Mus ----

void MainWindow::mousePressEvent(QMouseEvent* ev) {
    QPoint local = ev->pos();

    // Avsluta aktiv meny
    openMenu_ = -1;
    activeMenu_ = nullptr;

    // Smileyn
    if (ev->button() == Qt::LeftButton && isOnSmiley(local)) {
        engine_.setFacePressed(true);
        mouse_.smileyDown = true;
        update();
        return;
    }

    // Mittenknapp → chord
    if (ev->button() == Qt::MiddleButton) {
        int col, row;
        if (colRowFromPoint(local, col, row) == 0) {
            onChord(col, row);
        }
        return;
    }

    // Vänsterknapp på bräde
    if (ev->button() == Qt::LeftButton) {
        int col, row;
        if (colRowFromPoint(local, col, row) == 0) {
            onLeftDown(col, row);
        }
        return;
    }

    // Högerknapp på bräde
    if (ev->button() == Qt::RightButton) {
        int col, row;
        if (colRowFromPoint(local, col, row) == 0) {
            onRightDown(col, row);
        }
    }
}

void MainWindow::mouseReleaseEvent(QMouseEvent* ev) {
    if (ev->button() == Qt::LeftButton) {
        if (mouse_.smileyDown) {
            engine_.setFacePressed(false);
            mouse_.smileyDown = false;
            newGame();
            return;
        }

        int col = -1, row = -1;
        colRowFromPoint(ev->pos(), col, row);
        bool inside = (col >= 0 && col < engine_.difficulty().cols &&
                       row >= 0 && row < engine_.difficulty().rows);

        bool sameCell = inside && mouse_.leftDown &&
                        col == mouse_.previewCol && row == mouse_.previewRow;

        onLeftUp(col, row, inside && sameCell);
        mouse_.leftDown = false;
        if (mouse_.chordActive) {
            mouse_.chordActive = false;
            chordPreviewCells_.clear();
        }
    } else if (ev->button() == Qt::RightButton) {
        mouse_.rightDown = false;
        if (mouse_.chordActive && !mouse_.leftDown) {
            mouse_.chordActive = false;
            chordPreviewCells_.clear();
        }
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent* ev) {
    if (mouse_.leftDown && mouse_.rightDown) {
        int col, row;
        if (colRowFromPoint(ev->pos(), col, row) == 0) {
            mouse_.previewCol = col;
            mouse_.previewRow = row;
            handleChordPreview(col, row);
            update();
        }
    }
}

void MainWindow::onLeftDown(int col, int row) {
    mouse_.leftDown = true;
    mouse_.validGesture = false;
    mouse_.previewCol = col;
    mouse_.previewRow = row;
    mouse_.globalStart = QCursor::pos();

    const Board& board = engine_.board();
    if (!board.inBounds(col, row)) return;
    const Cell& cell = board.at(col, row);

    if (mouse_.rightDown && cell.state == CellState::Revealed && cell.adjacent > 0) {
        mouse_.chordActive = true;
        mouse_.validGesture = true;
        handleChordPreview(col, row);
        engine_.setFacePressed(true);
        update();
        return;
    }

    engine_.setFacePressed(true);
    update();
}

void MainWindow::onLeftUp(int col, int row, bool pressedInside) {
    if (col >= 0 && col < engine_.difficulty().cols &&
        row >= 0 && row < engine_.difficulty().rows) {
        engine_.setFacePressed(false);
    }
    update();

    if (!pressedInside) {
        mouse_.chordActive = false;
        chordPreviewCells_.clear();
        return;
    }

    if (mouse_.chordActive) {
        mouse_.chordActive = false;
        chordPreviewCells_.clear();
        engine_.chord(col, row);
        if (engine_.status() == GameStatus::Won || engine_.status() == GameStatus::Lost) {
            timer_->stop();
        } else {
            timer_->start();
        }
        update();
        return;
    }

    if (engine_.status() != GameStatus::Playing && engine_.status() != GameStatus::Ready) {
        update();
        return;
    }

    const Board& board = engine_.board();
    if (!board.inBounds(col, row)) return;
    const Cell& cell = board.at(col, row);

    if (cell.state == CellState::Hidden) {
        engine_.reveal(col, row);
        if (engine_.status() == GameStatus::Playing) {
            timer_->start();
        } else {
            timer_->stop();
        }
    }

    chordPreviewCells_.clear();
    update();
}

void MainWindow::onRightDown(int col, int row) {
    mouse_.rightDown = true;
    if (mouse_.leftDown) {
        mouse_.chordActive = true;
        mouse_.validGesture = true;
        handleChordPreview(col, row);
        update();
        return;
    }
    // Endast högerknapp — flagga/rubra ruta (på stängda rutor)
    engine_.toggleFlag(col, row);
    update();
}

void MainWindow::handleChordPreview(int col, int row) {
    const Board& board = engine_.board();
    if (!board.inBounds(col, row)) return;
    const Cell& cell = board.at(col, row);

    if (cell.state != CellState::Revealed || cell.adjacent == 0) {
        chordPreviewCells_.clear();
        return;
    }

    chordPreviewCells_.clear();
    auto neighbors = board.neighbors(col, row);
    for (auto& nb : neighbors) {
        const Cell& nc = board.at(nb.col, nb.row);
        if (nc.state == CellState::Hidden) {
            chordPreviewCells_.append({nb.col, nb.row});
        }
    }
}

void MainWindow::onChord(int col, int row) {
    const Board& board = engine_.board();
    if (!board.inBounds(col, row)) return;
    const Cell& cell = board.at(col, row);
    if (cell.state != CellState::Revealed || cell.adjacent == 0) return;
    if (engine_.status() != GameStatus::Playing) return;

    engine_.chord(col, row);
    if (engine_.status() == GameStatus::Won || engine_.status() == GameStatus::Lost) {
        timer_->stop();
    } else {
        timer_->start();
    }
    update();
}

// ---- Tangentbord ----

void MainWindow::keyPressEvent(QKeyEvent* ev) {
    if (ev->modifiers() == Qt::AltModifier) {
        if (ev->key() == Qt::Key_G) { openGameMenu(); return; }
        if (ev->key() == Qt::Key_H) { openHelpMenu(); return; }
    }

    if (ev->key() == Qt::Key_F2) {
        newGame();
        return;
    }

    if (ev->key() == Qt::Key_Left) {
        focusPos_.rx() = std::max(0, focusPos_.x() - 1);
        focusVisible_ = true;
        update();
        return;
    } else if (ev->key() == Qt::Key_Right) {
        focusPos_.rx() = std::min(engine_.difficulty().cols - 1, focusPos_.x() + 1);
        focusVisible_ = true;
        update();
        return;
    } else if (ev->key() == Qt::Key_Up) {
        focusPos_.ry() = std::max(0, focusPos_.y() - 1);
        focusVisible_ = true;
        update();
        return;
    } else if (ev->key() == Qt::Key_Down) {
        focusPos_.ry() = std::min(engine_.difficulty().rows - 1, focusPos_.y() + 1);
        focusVisible_ = true;
        update();
        return;
    } else if (ev->key() == Qt::Key_Space || ev->key() == Qt::Key_Return) {
        int col = focusPos_.x();
        int row = focusPos_.y();
        if (engine_.board().inBounds(col, row)) {
            engine_.reveal(col, row);
            if (engine_.status() == GameStatus::Playing) timer_->start();
            else { timer_->stop(); }
        }
        return;
    } else if (ev->key() == Qt::Key_F) {
        int col = focusPos_.x();
        int row = focusPos_.y();
        if (engine_.board().inBounds(col, row)) {
            engine_.toggleFlag(col, row);
            update();
        }
        return;
    }

    QWidget::keyPressEvent(ev);
}
