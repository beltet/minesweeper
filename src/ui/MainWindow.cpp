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
        } else if (engine_.status() == GameStatus::Won) {
            // Spara bästa tid vid vinst
            settings_.saveBestTime(engine_.difficulty().cols,
                                   engine_.difficulty().rows,
                                   engine_.difficulty().mines,
                                   engine_.elapsedSeconds());
            timer_->stop();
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
    actionMarks_->setChecked(settings_.allowQuestionMarks());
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
    // Jämför HELA Difficulty (inkl. minantal), inte bara dimensioner.
    Difficulty d = settings_.difficulty();
    radioBeginner_->setChecked(d == Difficulty::beginner());
    radioIntermediate_->setChecked(d == Difficulty::intermediate());
    radioExpert_->setChecked(d == Difficulty::expert());
}

void MainWindow::newGame() {
    timer_->stop();
    engine_.newGame(settings_.difficulty());
    mouse_ = {};
    chordPreviewCells_.clear();
    openMenu_ = -1;
    focusPos_ = QPoint(0, 0);   // Återställ fokus till (0,0)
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

void MainWindow::toggleMarks(bool checked) {
    // Ansluter till triggered(bool) — inget väntevärde, ingen invertering.
    settings_.setAllowQuestionMarks(checked);
    engine_.setAllowQuestionMarks(checked);
}

void MainWindow::showBestTimes() {
    QString msg;
    bool hasAny = false;

    auto addEntry = [&](const Difficulty& d, const QString& label) {
        QString t = settings_.bestTimeForDifficulty(d);
        if (!t.isEmpty()) {
            msg += QString("%1: %2\n").arg(label, t);
            hasAny = true;
        }
    };

    addEntry(Difficulty::beginner(), "Beginner");
    addEntry(Difficulty::intermediate(), "Intermediate");
    addEntry(Difficulty::expert(), "Expert");

    if (!hasAny) {
        QMessageBox::information(this, "Best Times",
            "No best times saved.");
    } else {
        QMessageBox::information(this, "Best Times",
            QString("Best Times\n\n%1").arg(msg.trimmed()));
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
        gameMenu_->popup(mapToGlobal(QPoint(0, 19)));
    }
}

void MainWindow::openHelpMenu() {
    openMenu_ = 1;
    if (helpMenu_) {
        helpMenu_->popup(mapToGlobal(QPoint(0, 19)));
    }
}

bool MainWindow::isOnMenuBar(QPoint pos) const {
    return pos.y() >= 0 && pos.y() < Theme::MENUBAR_H;
}

int MainWindow::menuBarHitTest(QPoint pos) const {
    if (!isOnMenuBar(pos)) return -1;

    QFont menuFont("Sans", 11);
    menuFont.setStyleStrategy(QFont::NoAntialias);
    QFontMetrics fm(menuFont);
    int gameX = 4;
    int gameW = fm.horizontalAdvance("Game");
    int helpX = 4 + gameW + 16;

    if (pos.x() >= gameX && pos.x() < gameX + gameW) return 0;  // Game
    if (pos.x() >= helpX) return 1;                                // Help

    return -1;
}

// ---- Layout ----

int MainWindow::clientW() const {
    return 16 * engine_.difficulty().cols + 20;
}

int MainWindow::clientH() const {
    return 16 * engine_.difficulty().rows + 79;
}

// Delad layout — samma funktion som GameRenderer::renderGame använder.
Theme::TopPanelLayout MainWindow::topPanelLayout() const {
    return Theme::calcTopPanelLayout(clientW());
}

int MainWindow::colRowFromPoint(QPoint pt, int& outCol, int& outRow) const {
    int c = boardInnerX();
    int r = boardInnerY();
    int cols = engine_.difficulty().cols;
    int rows = engine_.difficulty().rows;

    // Kontrollera att punkten är inom brädets rektangel FÖRE division
    // för att undvika truncation-mot-noll som ger (9-10)/16 == 0.
    QRect boardRect(c, r, 16 * cols, 16 * rows);
    if (!boardRect.contains(pt)) {
        outCol = -1;
        outRow = -1;
        return -1;
    }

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
    auto layout = topPanelLayout();
    int sx = layout.smileyX;
    int sy = Theme::SMILEY_Y;
    return pos.x() >= sx && pos.x() < sx + Theme::SMILEY_SIZE &&
           pos.y() >= sy && pos.y() < sy + Theme::SMILEY_SIZE;
}

// ---- Rendering (endast OverlayState → renderGame) ----

void MainWindow::paintEvent(QPaintEvent*) {
    // Bygg OverlayState från widgetens faktiska mus- och fokusstate
    OverlayState ov;
    ov.facePressed = engine_.isFacePressed();
    // smileyPressed: endast true vid ren smiley-tryck (ej chord-gest)
    ov.smileyPressed = mouse_.smileyDown && !mouse_.chordActive;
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

    // Menyradshittest — öppna meny istället för att påverka brädet
    if (isOnMenuBar(local)) {
        int hit = menuBarHitTest(local);
        if (hit == 0) { openGameMenu(); return; }
        if (hit == 1) { openHelpMenu(); return; }
        // Klick utanför menytext men inom menyraden — ignorera brädet
        return;
    }

    // Smileyn
    if (ev->button() == Qt::LeftButton && isOnSmiley(local)) {
        engine_.setFacePressed(true);
        mouse_.smileyDown = true;
        mouse_.smileyPressPos = local;
        update();
        return;
    }

    // Mittenknapp → chord med förhandsvisning (verkställ vid release)
    if (ev->button() == Qt::MiddleButton) {
        int col, row;
        if (colRowFromPoint(local, col, row) == 0) {
            // Förhandsvisning vid press
            mouse_.midButtonDown = true;
            mouse_.midButtonCol = col;
            mouse_.midButtonRow = row;
            engine_.setFacePressed(true);
            handleChordPreview(col, row);
            update();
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
    QPoint local = ev->pos();

    if (ev->button() == Qt::LeftButton) {
        // Smileyn — endasnytt spel OM släppet sker inom smileyns rektangel
        if (mouse_.smileyDown) {
            engine_.setFacePressed(false);
            mouse_.smileyDown = false;
            if (isOnSmiley(local)) {
                newGame();
            }
            // Annars: inget händer, brädet oförändrat
            update();
            return;
        }

        int col = -1, row = -1;
        colRowFromPoint(local, col, row);
        bool inside = (col >= 0 && col < engine_.difficulty().cols &&
                       row >= 0 && row < engine_.difficulty().rows);

        // Tvåknappschord: vänster release — verkställ chord om båda knappar är nere
        // och släppet sker på samma ruta.
        if (inside && mouse_.leftDown && mouse_.rightDown && mouse_.chordActive) {
            bool sameCell = (col == mouse_.previewCol && row == mouse_.previewRow);
            if (sameCell) {
                onLeftUp(col, row, true);
                return;
            }
        }

        bool sameCell = inside && mouse_.leftDown &&
                        col == mouse_.previewCol && row == mouse_.previewRow;

        onLeftUp(col, row, inside && sameCell);
        mouse_.leftDown = false;
        if (mouse_.chordActive) {
            mouse_.chordActive = false;
            chordPreviewCells_.clear();
        }
    } else if (ev->button() == Qt::RightButton) {
        // Tvåknappschord: höger release — verkställ chord om vänster är nere
        // och släppet sker på samma ruta. Annars: avbryt.
        if (mouse_.leftDown && mouse_.chordActive && mouse_.rightDown) {
            int col = -1, row = -1;
            colRowFromPoint(local, col, row);
            bool inside = (col >= 0 && col < engine_.difficulty().cols &&
                           row >= 0 && row < engine_.difficulty().rows);
            if (inside) {
                bool sameCell = (col == mouse_.previewCol && row == mouse_.previewRow);
                if (sameCell) {
                    onRightUp();
                    mouse_.rightDown = false;
                    return;
                }
            }
            // Avbryt chord — släppet utanför mål
            mouse_.chordActive = false;
            chordPreviewCells_.clear();
        }
        mouse_.rightDown = false;
    } else if (ev->button() == Qt::MiddleButton) {
        // Mittenknapp release: chord om release på samma ruta, annars avbryt
        mouse_.midButtonDown = false;
        int col = -1, row = -1;
        colRowFromPoint(local, col, row);
        bool sameCell = (col == mouse_.midButtonCol && row == mouse_.midButtonRow);
        if (sameCell) {
            // Verkställ chord
            onChord(mouse_.midButtonCol, mouse_.midButtonRow);
        }
        // Avbryt/chordPreview rensas i alla fall
        chordPreviewCells_.clear();
        engine_.setFacePressed(false);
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

void MainWindow::onRightUp() {
    // Tvåknappschord verkställdes vid höger release på samma ruta
    if (mouse_.chordActive) {
        int col = mouse_.previewCol;
        int row = mouse_.previewRow;
        onChord(col, row);
        mouse_.chordActive = false;
        chordPreviewCells_.clear();
    }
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
            // Chord — timer kan redan vara igång, starta ej om
            // (timer startas endast vid Ready→Playing)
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
        // Timer: endast start vid Ready→Playing övergång
        if (engine_.status() == GameStatus::Playing && !timer_->isActive()) {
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
    // Timer startas endast vid Ready→Playing; chord sker bara i Playing.
    if (engine_.status() == GameStatus::Won || engine_.status() == GameStatus::Lost) {
        timer_->stop();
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
        update();  // Rita slutläget omedelbart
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

void MainWindow::focusOutEvent(QFocusEvent*) {
    // Dölj fokusmarkering när widgeten inte har fokus
    focusVisible_ = false;
    update();
}
