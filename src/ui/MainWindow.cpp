#include "MainWindow.h"
#include "Settings.h"
#include "CustomDialog.h"
#include "LanguageManager.h"
#include "Theme.h"
#include "Bevel.h"
#include <QMenu>
#include <cmath>
#include <QActionGroup>
#include <QMessageBox>
#include <QPushButton>
#include <QApplication>
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QScreen>
#include <QDialog>
#include <QVBoxLayout>
#include <QLabel>
#include <QDialogButtonBox>
#include "GameEngine.h"

// ================================================================
// PRIVATE LOCAL INTERNAL: ResetConfirmationDialog
//
// Replaces QMessageBox to eliminate native Enter-focus safety bug.
// Policy: Return/Enter/Escape always reject — never confirm.
// Only explicit Reset button click sets confirmed=true and accepts.
// ================================================================
namespace {

class ResetConfirmationDialog : public QDialog {
    // No Q_OBJECT — no internal signals/slots needed;
    // all connections are external lambdas.
    // No public forceClose — only accept/reject via button clicks.
public:
    explicit ResetConfirmationDialog(QWidget* parent)
        : QDialog(parent)
        , confirmed_(false)
    {
        setWindowFlags(Qt::Dialog | Qt::WindowStaysOnTopHint);
        setModal(true);
        setObjectName("ResetConfirmationDialog");

        auto* layout = new QVBoxLayout(this);

        QLabel* titleLabel = new QLabel(this);
        titleLabel->setObjectName("confirmTitleLabel");
        titleLabel->setStyleSheet("font-weight: bold;");
        layout->addWidget(titleLabel);

        QLabel* textLabel = new QLabel(this);
        textLabel->setObjectName("confirmTextLabel");
        textLabel->setWordWrap(true);
        layout->addWidget(textLabel);

        QLabel* detailLabel = new QLabel(this);
        detailLabel->setObjectName("confirmDetailLabel");
        detailLabel->setWordWrap(true);
        detailLabel->setStyleSheet("font-size: small;");
        layout->addWidget(detailLabel);

        // QDialogButtonBox with exactly two custom buttons
        auto* btnBox = new QDialogButtonBox(this);
        btnBox->setObjectName("confirmButtonBox");

        resetBtn_ = btnBox->addButton("", QDialogButtonBox::ResetRole);
        resetBtn_->setObjectName("confirmResetButton");
        resetBtn_->setAutoDefault(false);
        resetBtn_->setDefault(false);

        cancelBtn_ = btnBox->addButton("", QDialogButtonBox::RejectRole);
        cancelBtn_->setObjectName("confirmCancelButton");
        cancelBtn_->setAutoDefault(false);
        cancelBtn_->setDefault(true);  // Cancel gets initial focus

        layout->addWidget(btnBox);

        // Button connections — ONLY reset click confirms
        connect(resetBtn_, &QPushButton::clicked, this, [this]() {
            confirmed_ = true;
            accept();
        });
        connect(cancelBtn_, &QPushButton::clicked, this, &QDialog::reject);
        // Also allow Escape via buttonBox rejected signal
        connect(btnBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

        // Initial focus on Cancel
        cancelBtn_->setFocus(Qt::OtherFocusReason);
    }

    void setLabels(const QString& title, const QString& text, const QString& detail,
                   const QString& resetText, const QString& cancelText) {
        findChild<QLabel*>("confirmTitleLabel")->setText(title);
        findChild<QLabel*>("confirmTextLabel")->setText(text);
        findChild<QLabel*>("confirmDetailLabel")->setText(detail);
        resetBtn_->setText(resetText);
        cancelBtn_->setText(cancelText);
    }

protected:
    // KEY EVENT POLICY: Return/Enter/Escape → reject WITHOUT confirming.
    // This is the safety-critical override — regardless of platform focus state.
    void keyPressEvent(QKeyEvent* ev) override {
        if (ev->key() == Qt::Key_Return || ev->key() == Qt::Key_Enter ||
            ev->key() == Qt::Key_Escape) {
            reject();  // Never confirm via keyboard
            return;
        }
        QDialog::keyPressEvent(ev);
    }

    // Window close → confirmed=false
    void closeEvent(QCloseEvent* ev) override {
        confirmed_ = false;
        QDialog::closeEvent(ev);
    }

public:
    // Accessor for tests: confirm only if explicit reset button was clicked
    bool confirmed() const { return confirmed_; }

private:
    bool confirmed_;
    QPushButton* resetBtn_ = nullptr;
    QPushButton* cancelBtn_ = nullptr;

    friend class TestFixes;
};

} // anonymous namespace

// ================================================================
// Helper: rebuild LUT cache when source or physical size changes.
// Returns true if the cache was rebuilt.
// If explicitDpr > 0, use it instead of devicePixelRatioF().
bool MainWindow::rebuildLutCache(qreal explicitDpr) {
    int logicalW = clientW();
    int logicalH = clientH();
    // Scaled logical target
    int scaledW = qRound(logicalW * currentScale_);
    int scaledH = qRound(logicalH * currentScale_);
    // Physical = scaled * DPR (use explicit if provided, else window DPR)
    double dpr = (explicitDpr > 0) ? explicitDpr : devicePixelRatioF();
    int physW = qRound(scaledW * dpr);
    int physH = qRound(scaledH * dpr);

    QSize newKey(logicalW, physW);  // logical source, physical dest
    QSize newKeyH(logicalH, physH); // logical sourceH, physical destH
    if ((newKey != _lutKey || newKeyH != _lutKeyH) || !qFuzzyCompare(_lutDpr, dpr)) {
        _lutKey = newKey;
        _lutKeyH = newKeyH;
        _lutDpr = dpr;
        _xMap = InputMapping::nearestAxis(logicalW, physW);
        _yMap = InputMapping::nearestAxis(logicalH, physH);
        return true;
    }
    return false;
}

// ================================================================
// Helper: strip mnemonic '&' from a display label.
// Handles single '&' (skip next char) and escaped '&&' (produce '&').
// ================================================================
static QString stripMnemonic(const QString& input) {
    QString out;
    out.reserve(input.size());
    for (int i = 0; i < input.size(); ++i) {
        if (input[i] == QLatin1Char('&')) {
            ++i;  // skip the mnemonic indicator '&'
            if (i >= input.size()) break;
            // If next char is also '&', it was escaped — keep one '&'
            if (input[i] == QLatin1Char('&')) {
                out += '&';
            } else {
                // Keep the mnemonic char (it's part of the display text)
                out += input[i];
            }
        } else {
            out += input[i];
        }
    }
    return out;
}

MainWindow::MainWindow(GameEngine& engine, Settings& settings, QWidget* parent)
    : QWidget(parent)
    , engine_(engine)
    , settings_(settings)
    , timer_(new QTimer(this))
{
    timer_->setObjectName("gameTimer");
    setFocusPolicy(Qt::StrongFocus);
    currentScale_ = settings_.scale();

    // Item A: initialise resize reconciliation
    _desiredClientSize = QSize(0, 0);
    _resizeRetryCount = 0;
    _reconcileTimer.setSingleShot(true);
    connect(&_reconcileTimer, &QTimer::timeout, this, &MainWindow::reconcileResize);

    timer_->setInterval(200);
    connect(timer_, &QTimer::timeout, this, [this]() {
        syncGameClockAndOutcome();
        update();
    });

    setupMenus();
    engine_.setAllowQuestionMarks(settings_.allowQuestionMarks());
    newGame();
    applyDifficultySize();
    updateDifficultyRadioButtons();
}

void MainWindow::setupMenus() {
    rebuildMenus();
}

void MainWindow::rebuildMenus() {
    auto& lang = LanguageManager::instance();
    auto l = lang.labels();

    {
        QMenu* oldGame = gameMenu_;
        gameMenu_ = new QMenu(l.gameMenu, this);
        connect(gameMenu_, &QMenu::aboutToHide, this, [this]() {
            openMenu_ = -1; update();
        });
        QAction* newAction = gameMenu_->addAction(l.newAction);
        newAction->setShortcut(QKeySequence(Qt::Key_F2));
        connect(newAction, &QAction::triggered, this, &MainWindow::newGame);
        gameMenu_->addSeparator();

        QActionGroup* diffGroup = new QActionGroup(this);
        radioBeginner_ = gameMenu_->addAction(l.beginner);
        radioBeginner_->setCheckable(true); radioBeginner_->setChecked(true);
        radioBeginner_->setShortcutContext(Qt::WindowShortcut);
        connect(radioBeginner_, &QAction::triggered, this, &MainWindow::newGameBeginner);
        diffGroup->addAction(radioBeginner_);

        radioIntermediate_ = gameMenu_->addAction(l.intermediate);
        radioIntermediate_->setCheckable(true);
        radioIntermediate_->setShortcutContext(Qt::WindowShortcut);
        connect(radioIntermediate_, &QAction::triggered, this, &MainWindow::newGameIntermediate);
        diffGroup->addAction(radioIntermediate_);

        radioExpert_ = gameMenu_->addAction(l.expert);
        radioExpert_->setCheckable(true);
        radioExpert_->setShortcutContext(Qt::WindowShortcut);
        connect(radioExpert_, &QAction::triggered, this, &MainWindow::newGameExpert);
        diffGroup->addAction(radioExpert_);

        QAction* customAction = gameMenu_->addAction(l.custom);
        customAction->setShortcutContext(Qt::WindowShortcut);
        connect(customAction, &QAction::triggered, this, &MainWindow::newGameCustom);
        gameMenu_->addSeparator();

        QActionGroup* scaleGroup = new QActionGroup(this);
        const char* scaleLabels[] = {"1\u00d7", "1.5\u00d7", "2\u00d7", "2.5\u00d7", "3\u00d7"};
        const double scaleValues[] = {1.0, 1.5, 2.0, 2.5, 3.0};
        int defaultIdx = 0;
        for (int i = 0; i < 5; ++i) {
            // Mnemonic on the number to avoid duplicates; space between label
            // and value fixes "Skalning1×" / "Scale1×".
            scaleActions_[i] = gameMenu_->addAction(
                QString("%1 %2").arg(l.scaleLabel, scaleLabels[i]));
            scaleActions_[i]->setCheckable(true);
            scaleActions_[i]->setShortcutContext(Qt::WindowShortcut);
            if (qFuzzyCompare(currentScale_, scaleValues[i])) {
                scaleActions_[i]->setChecked(true);
                defaultIdx = i;
            }
            connect(scaleActions_[i], &QAction::triggered, this, [this, i]() {
                onScaleChange(i);
            });
            scaleGroup->addAction(scaleActions_[i]);
        }
        if (!scaleActions_[defaultIdx]->isChecked()) {
            scaleActions_[0]->setChecked(true);
        }
        gameMenu_->addSeparator();

        // Language submenu (Item C)
        langMenu_ = new QMenu(l.languageMenu, this);
        langEnAction_ = langMenu_->addAction(l.langEnglish);
        langSvAction_ = langMenu_->addAction(l.langSwedish);
        QActionGroup* langGroup = new QActionGroup(this);
        langEnAction_->setCheckable(true);
        langSvAction_->setCheckable(true);
        langGroup->addAction(langEnAction_);
        langGroup->addAction(langSvAction_);
        if (lang.language() == LanguageManager::Lang::Sv) {
            langSvAction_->setChecked(true);
        } else {
            langEnAction_->setChecked(true);
        }
        connect(langEnAction_, &QAction::triggered, this, [this]() {
            LanguageManager::instance().setLanguage(LanguageManager::Lang::En);
            onLanguageChange();
        });
        connect(langSvAction_, &QAction::triggered, this, [this]() {
            LanguageManager::instance().setLanguage(LanguageManager::Lang::Sv);
            onLanguageChange();
        });
        gameMenu_->addMenu(langMenu_);
        gameMenu_->addSeparator();

        actionMarks_ = gameMenu_->addAction(l.marks);
        actionMarks_->setCheckable(true);
        actionMarks_->setChecked(settings_.allowQuestionMarks());
        actionMarks_->setShortcutContext(Qt::WindowShortcut);
        connect(actionMarks_, &QAction::triggered, this, &MainWindow::toggleMarks);
        {
            QAction* bestAction = gameMenu_->addAction(l.bestTimes);
            bestAction->setShortcutContext(Qt::WindowShortcut);
            connect(bestAction, &QAction::triggered, this, &MainWindow::showBestTimes);
        }
        gameMenu_->addSeparator();
        {
            QAction* exitAction = gameMenu_->addAction(l.exit);
            exitAction->setShortcutContext(Qt::WindowShortcut);
            connect(exitAction, &QAction::triggered, qApp, &QApplication::quit);
        }
        if (oldGame) oldGame->deleteLater();
    }

    {
        QMenu* oldHelp = helpMenu_;
        helpMenu_ = new QMenu(l.helpMenu, this);
        connect(helpMenu_, &QMenu::aboutToHide, this, [this]() {
            openMenu_ = -1; update();
        });
        {
            QAction* aboutAction = helpMenu_->addAction(l.about);
            aboutAction->setShortcutContext(Qt::WindowShortcut);
            connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
        }
        if (oldHelp) oldHelp->deleteLater();
    }
    applyPopupStyle(currentScale_);
}

void MainWindow::onLanguageChange() {
    auto& lang = LanguageManager::instance();
    auto l = lang.labels();
    setWindowTitle(l.appTitle);
    rebuildMenus();
    updateDifficultyRadioButtons();
    if (customDialog_) customDialog_->updateLanguage();
    // Force repaint — cache removed, but still trigger an update
    update();
}

void MainWindow::applyPopupStyle(double scale) {
    QString menuStyle =
        "QMenu {"
        "  background-color: rgb(192,192,192);"
        "  border: 1px solid rgb(0,0,0);"
        "  color: rgb(0, 0, 0);"
        "}"
        "QMenu::item {"
        "  padding: %1px %2px %1px %3px;"
        "  background-color: transparent;"
        "  color: rgb(0, 0, 0);"
        "}"
        "QMenu::item:selected {"
        "  background-color: rgb(0,0,128);"
        "  color: rgb(255,255,255);"
        "}"
        "QMenu::item:disabled {"
        "  color: rgb(0, 0, 0);"
        "}"
        "QMenu::separator {"
        "  height: %4px;"
        "  background: rgb(80,80,80);"
        "  margin: %5px %6px;"
        "}";
    int padV = qRound(2 * scale);
    int padH = qRound(18 * scale);
    int padL = qRound(6 * scale);
    int sepH = qRound(1 * scale);
    int sepM = qRound(2 * scale);
    int sepMH = qRound(4 * scale);
    QString style = menuStyle.arg(QString::number(padV), QString::number(padH),
        QString::number(padL), QString::number(sepH),
        QString::number(sepM), QString::number(sepMH));
    // Scaled font — menuFont now takes appScale for crisp text at all scales.
    QFont menuFont = Theme::menuFont(currentScale_);
    if (gameMenu_) { gameMenu_->setStyleSheet(style); gameMenu_->setFont(menuFont); }
    if (helpMenu_) { helpMenu_->setStyleSheet(style); helpMenu_->setFont(menuFont); }
    if (langMenu_)  { langMenu_->setStyleSheet(style); langMenu_->setFont(menuFont); }
}

void MainWindow::updateDifficultyRadioButtons() {
    auto& lang = LanguageManager::instance();
    auto l = lang.labels();
    radioBeginner_->setText(l.beginner);
    radioIntermediate_->setText(l.intermediate);
    radioExpert_->setText(l.expert);
    Difficulty d = settings_.difficulty();
    radioBeginner_->setChecked(d == Difficulty::beginner());
    radioIntermediate_->setChecked(d == Difficulty::intermediate());
    radioExpert_->setChecked(d == Difficulty::expert());
}

Theme::MenuRects MainWindow::finalMenuRects() const {
    auto& lang = LanguageManager::instance();
    QString cleanGame = stripMnemonic(lang.labels().gameMenu);
    QString cleanHelp = stripMnemonic(lang.labels().helpMenu);
    QFontMetrics fm(Theme::menuFont(currentScale_));
    return Theme::calcMenuRects(fm, cleanGame, cleanHelp, currentScale_);
}

/* === Item A: Resize reconciliation — bounded 5 attempts === */
void MainWindow::setDesiredClientSize(int w, int h) {
    // _desiredClientSize is the FINAL SCALED LOGICAL target.
    int scaledW = qRound(w * currentScale_);
    int scaledH = qRound(h * currentScale_);
    QSize newDesired = QSize(scaledW, scaledH);
    bool targetChanged = (newDesired != _desiredClientSize);
    _desiredClientSize = newDesired;
    if (targetChanged) {
        _resizeRetryCount = 0;
    }
    // _desiredClientSize IS the target — set directly, no double scale.
    setFixedSize(_desiredClientSize.width(), _desiredClientSize.height());
    // No counter increment here — resizeEvent handles queuing.
    (void)targetChanged;  // suppress unused warning; targetChanged affects _resizeRetryCount above
}

void MainWindow::applyDifficultySize() {
    Difficulty d;
    if (engine_.board().cols() > 0 && engine_.board().rows() > 0) {
        d.cols = engine_.board().cols();
        d.rows = engine_.board().rows();
    } else {
        d = settings_.difficulty();
    }
    int logicalW = 16 * d.cols + 20;
    int logicalH = 16 * d.rows + 79;
    // setDesiredClientSize now treats its arguments as base logical size
    // and stores the FINAL SCALED LOGICAL target internally.
    setDesiredClientSize(logicalW, logicalH);
    // Reset LUT cache — difficulty change may alter dimensions.
    _xMap.clear();
    _yMap.clear();
    _lutKey = QSize(0, 0);
    _lutKeyH = QSize(0, 0);
}

void MainWindow::resizeEvent(QResizeEvent* ev) {
    QSize currentSize = size();
    QSize latestTarget = _desiredClientSize;
    // Only queue when normal visible and size != final target.
    // Use QWidget::isWindow() — isWindowType()==Qt::Window is a flag-compare
    // that is always false for MainWindow (a QWidget), so the gate never opens.
    if (QWidget::isWindow() && isVisible() && currentSize != latestTarget) {
        if (_resizeRetryCount < 5 && !_reconcileQueued) {
            _reconcileQueued = true;
            _reconcileTimer.start(0);
        }
        // NEVER increment counter, NEVER reset counter on success.
    }
    QWidget::resizeEvent(ev);
}

void MainWindow::reconcileResize() {
    _reconcileQueued = false;

    // Visibility gate — hidden/minimized/maximized/fullscreen: skip.
    if (!isVisible() || isMinimized() || isMaximized() || isFullScreen()) {
        return;
    }

    QSize current = size();
    QSize latestTarget = _desiredClientSize;

    // If size already matches latest target → return WITHOUT counter reset.
    if (current == latestTarget) {
        return;
    }

    // Exhausted → explicit warning, stop trying. Guard BEFORE increment.
    if (_resizeRetryCount >= 5) {
        qWarning() << "MainWindow: resize budget exhausted ("
                   << _resizeRetryCount << "attempts) at target" << latestTarget
                   << "current" << current;
        return;
    }

    // ++attempts THEN resize(latestTarget).
    ++_resizeRetryCount;
    // _desiredClientSize already stores the scaled logical target — use directly.
    resize(latestTarget.width(), latestTarget.height());
    update();

    // After call: if still mismatched, queue again or log exhausted.
    if (size() != latestTarget) {
        if (_resizeRetryCount < 5) {
            _reconcileQueued = true;
            _reconcileTimer.start(0);
        } else {
            qWarning() << "MainWindow: resize budget exhausted ("
                       << _resizeRetryCount << "attempts) at target" << latestTarget
                       << "current" << current;
        }
    }
}

void MainWindow::moveEvent(QMoveEvent*) {
    QScreen* screen = this->screen();
    if (screen) {
        qreal newDpr = screen->devicePixelRatio();
        if (qFuzzyCompare(_lastDpr, newDpr)) return;
        _lastDpr = newDpr;
        update();
    }
}

/* === Item B: Pixel-sharp raster (no cache — always renders fresh) === */
QSize MainWindow::logicalClientSize() const {
    return QSize(clientW(), clientH());
}

QImage MainWindow::renderCanonical() const {
    QSize logical = logicalClientSize();
    QImage img(logical.width(), logical.height(), QImage::Format_RGB32);
    img.fill(0);
    {
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, false);
        p.setRenderHint(QPainter::TextAntialiasing, false);
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
        OverlayState ov;
        ov.facePressed = engine_.isFacePressed();
        ov.smileyPressed = mouse_.smileyDown && !mouse_.chordActive;
        ov.gestureActive = mouse_.leftDown || mouse_.midButtonDown || mouse_.chordActive;
        ov.pressedCol = mouse_.previewCol;
        ov.pressedRow = mouse_.previewRow;
        ov.chordPreview.clear();
        for (auto& cp : chordPreviewCells_)
            ov.chordPreview.push_back({cp.x(), cp.y()});
        if (focusVisible_ &&
            engine_.status() != GameStatus::Won &&
            engine_.status() != GameStatus::Lost) {
            ov.focusCol = focusPos_.x();
            ov.focusRow = focusPos_.y();
        }
        ov.openMenu = openMenu_;
        ov.paintMenuText = false;  // live UI paints menu bar text in paintEvent; CLI screenshots keep default true
        // Pass CLEAN (mnemonic-stripped) localized menu bar labels
        auto& lang = LanguageManager::instance();
        auto l = lang.labels();
        ov.menuGameLabel = stripMnemonic(l.gameMenu);
        ov.menuHelpLabel = stripMnemonic(l.helpMenu);
        ::renderGame(p, engine_, logical, ov);
    }
    return img;
}

QImage MainWindow::buildPresentation() const {
    // Physical target = (logical size * app scale) * DPR.
    // Canonical image is rendered at DPR=1, scale=1 (base logical size).
    // Scaled logical = base logical * currentScale_.
    QSize logical = logicalClientSize();
    qreal dpr = devicePixelRatioF();

    // Scaled logical client size (what the widget actually displays at 1x DPR)
    int scaledW = qRound(logical.width() * currentScale_);
    int scaledH = qRound(logical.height() * currentScale_);

    // Physical size = scaled logical * DPR
    int physW = qRound(scaledW * dpr);
    int physH = qRound(scaledH * dpr);
    if (physW <= 0 || physH <= 0) return QImage();

    // Render canonical at base logical size (DPR1, scale1) — every paint.
    // No cache: this avoids stale flags while Ready, preview/focus/menu/language.
    QImage canonical = renderCanonical();

    // Scale canonical to physical target — fill the exact target area.
    QImage scaled = canonical.scaled(physW, physH,
        Qt::IgnoreAspectRatio, Qt::FastTransformation);
    scaled.setDevicePixelRatio(dpr);
    return scaled;
}

void MainWindow::paintEvent(QPaintEvent*) {
    // Item B: Build and draw presentation on every paint.
    // No cache: always render canonical fresh to capture all state changes
    // (flags, reveals, overlays, focus, language changes).
    rebuildLutCache();
    _presentationBuffer = buildPresentation();
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform, false);
    if (!_presentationBuffer.isNull())
        p.drawImage(0, 0, _presentationBuffer);

    // === Paint menu bar background + text at final resolution ===
    // OVERWRITE duplicate bevel baked into presentation buffer.
    {
        int barH = qRound(19.0 * currentScale_);
        p.fillRect(QRect(0, 0, width(), barH), Theme::COLOR_BACKGROUND);
    }
    {
        auto rects = finalMenuRects();
        p.setFont(Theme::menuFont(currentScale_));
        p.setPen(Qt::black);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        // "Game" / localized label
        {
            QRect mr = rects.game;
            QRect textRect = mr.adjusted(qRound(4.0 * currentScale_), 0,
                                         -qRound(4.0 * currentScale_), 0);
            p.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                       stripMnemonic(LanguageManager::instance().labels().gameMenu));

            if (openMenu_ == 0) {
                p.setPen(Theme::COLOR_LIGHT);
                p.drawLine(mr.left(), mr.top(), mr.right(), mr.top());
                p.drawLine(mr.left(), mr.top(), mr.left(), mr.bottom());
                p.setPen(Theme::COLOR_DARK);
                p.drawLine(mr.left(), mr.bottom(), mr.right(), mr.bottom());
                p.drawLine(mr.right(), mr.top(), mr.right(), mr.bottom());
            }
            p.setPen(Qt::black);
        }

        // "Help" / localized label
        {
            QRect mr = rects.help;
            QRect textRect = mr.adjusted(qRound(4.0 * currentScale_), 0,
                                         -qRound(4.0 * currentScale_), 0);
            p.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                       stripMnemonic(LanguageManager::instance().labels().helpMenu));

            if (openMenu_ == 1) {
                p.setPen(Theme::COLOR_LIGHT);
                p.drawLine(mr.left(), mr.top(), mr.right(), mr.top());
                p.drawLine(mr.left(), mr.top(), mr.left(), mr.bottom());
                p.setPen(Theme::COLOR_DARK);
                p.drawLine(mr.left(), mr.bottom(), mr.right(), mr.bottom());
                p.drawLine(mr.right(), mr.top(), mr.right(), mr.bottom());
            }
            p.setPen(Qt::black);
        }
    }
}

/* === Game actions === */
void MainWindow::newGame() {
    timer_->stop();
    engine_.newGame(settings_.difficulty());
    mouse_ = {};
    chordPreviewCells_.clear();
    openMenu_ = -1;
    focusPos_ = QPoint(0, 0);
    baseSeconds_ = 0;
    bestTimeRecorded_ = false;
    playClock_.invalidate();
    update();
}

void MainWindow::newGameBeginner() {
    Difficulty d = Difficulty::beginner();
    settings_.setDifficulty(d);
    newGame();
    updateDifficultyRadioButtons();
    applyDifficultySize();
}

void MainWindow::newGameIntermediate() {
    Difficulty d = Difficulty::intermediate();
    settings_.setDifficulty(d);
    newGame();
    updateDifficultyRadioButtons();
    applyDifficultySize();
}

void MainWindow::newGameExpert() {
    Difficulty d = Difficulty::expert();
    settings_.setDifficulty(d);
    newGame();
    updateDifficultyRadioButtons();
    applyDifficultySize();
}

void MainWindow::newGameCustom() {
    if (!customDialog_) customDialog_ = new CustomDialog(this);
    Difficulty cur = settings_.difficulty();
    customDialog_->setCurrent(cur);
    if (customDialog_->exec() == QDialog::Accepted) {
        Difficulty d = customDialog_->difficulty();
        if (d.isValid()) {
            settings_.setDifficulty(d);
            newGame();
            updateDifficultyRadioButtons();
            applyDifficultySize();
        }
    }
}

void MainWindow::toggleMarks(bool checked) {
    settings_.setAllowQuestionMarks(checked);
    engine_.setAllowQuestionMarks(checked);
}

QString MainWindow::bestTimesText() const {
    auto& lang = LanguageManager::instance();
    auto l = lang.labels();
    QString out;
    bool hasAny = false;
    auto addPreset = [&](const Difficulty& d, const QString& label) {
        QString t = settings_.bestTimeForDifficulty(d);
        if (!t.isEmpty()) {
            int secs = t.section(' ', 0, 0).toInt();
            QString display = (secs == 0) ? "<1 s" : t;
            // Strip mnemonic '&' from display labels
            QString strippedLabel = stripMnemonic(label);
            out += QString("%1: %2\n").arg(strippedLabel, display);
            hasAny = true;
        }
    };
    addPreset(Difficulty::beginner(), l.beginner);
    addPreset(Difficulty::intermediate(), l.intermediate);
    addPreset(Difficulty::expert(), l.expert);
    if (!hasAny) return l.noBestTimes;
    return out.trimmed();
}

bool MainWindow::bestTimesHasPresets() const {
    return settings_.hasBestTimePresets();
}

void MainWindow::showBestTimes() {
    auto& lang = LanguageManager::instance();
    auto l = lang.labels();

    QString body;
    if (bestTimesHasPresets()) {
        body = QString("%1\n\n%2").arg(l.bestTimesTitle, bestTimesText());
    } else {
        body = l.noBestTimes;
    }

    bool hasPresets = bestTimesHasPresets();

    // ---- Custom BestTimes dialog (stays open on Reset) ----
    QDialog bestTimesDlg(this);
    bestTimesDlg.setWindowFlags(Qt::Dialog | Qt::WindowStaysOnTopHint);
    bestTimesDlg.setWindowTitle(l.bestTimesTitle);
    bestTimesDlg.setModal(true);
    bestTimesDlg.setObjectName("BestTimesDialog");

    QVBoxLayout* dlgLayout = new QVBoxLayout(&bestTimesDlg);
    QLabel* bodyLabel = new QLabel(body, &bestTimesDlg);
    bodyLabel->setObjectName("bestTimesBodyLabel");
    dlgLayout->addWidget(bodyLabel);

    QDialogButtonBox* btnBox = new QDialogButtonBox(&bestTimesDlg);
    btnBox->setObjectName("bestTimesButtonBox");
    QPushButton* btnOk = btnBox->addButton(l.ok, QDialogButtonBox::AcceptRole);
    QPushButton* btnReset = btnBox->addButton(l.resetBestTimesLabel, QDialogButtonBox::ResetRole);
    btnReset->setEnabled(hasPresets);
    dlgLayout->addWidget(btnBox);

    // OK → close the dialog
    connect(btnOk, &QPushButton::clicked, &bestTimesDlg, &QDialog::accept);
    // Escape → close (rejected is emitted on Escape)
    connect(&bestTimesDlg, &QDialog::rejected, &bestTimesDlg, &QDialog::accept);
    // Reset → perform reset
    connect(btnReset, &QPushButton::clicked, &bestTimesDlg, [&]() {
        // ---- Confirmation dialog: private QDialog subclass ----
        ResetConfirmationDialog confirm(this);
        confirm.setLabels(l.confirmResetTitle, l.confirmResetText,
                          l.confirmResetDetail,
                          l.confirmResetYes, l.confirmResetNo);
        (void)confirm.exec();  // exec() result alone never authorizes — check confirmed bool

        // exec() result alone never authorizes — check confirmed bool
        if (!confirm.confirmed()) {
            return; // Cancel/Escape/Close — BestTimes dialog stays open
        }

        // ---- Explicit button-pointer guard only ----
        bool ok = settings_.clearBestTimes();
        if (!ok) {
            // Error — show localized error message
            QDialog errDlg(this);
            errDlg.setWindowFlags(Qt::Dialog | Qt::WindowStaysOnTopHint);
            errDlg.setWindowTitle(l.resetError);
            errDlg.setModal(true);
            QVBoxLayout* errLayout = new QVBoxLayout(&errDlg);
            errLayout->addWidget(new QLabel(l.resetError, &errDlg));
            QDialogButtonBox* errBox = new QDialogButtonBox(&errDlg);
            QPushButton* errBtn = errBox->addButton(l.ok, QDialogButtonBox::AcceptRole);
            errLayout->addWidget(errBox);
            connect(errBtn, &QPushButton::clicked, &errDlg, &QDialog::accept);
            connect(&errDlg, &QDialog::rejected, &errDlg, &QDialog::accept);
            errBtn->setDefault(true);
            errDlg.exec();
            // On error, do NOT update the dialog — keep showing old data
            return;
        }
        // Success: refresh body text, disable reset — dialog stays open
        body = bestTimesHasPresets()
                   ? QString("%1\n\n%2").arg(l.bestTimesTitle, bestTimesText())
                   : l.noBestTimes;
        bodyLabel->setText(body);
        btnReset->setEnabled(false);
        // DO NOT call bestTimesDlg.accept() — keep dialog open until user clicks OK
    });

    // Set OK as default button for Escape handling
    btnOk->setDefault(true);

    bestTimesDlg.exec();
}

void MainWindow::showAbout() {
    auto& lang = LanguageManager::instance();
    auto l = lang.labels();
    // Use SHORT localized title, full HTML body in text
    QMessageBox msg(QMessageBox::Information,
                    l.aboutTitle,
                    l.aboutText,
                    QMessageBox::StandardButton(0), this);
    msg.addButton(l.ok, QMessageBox::AcceptRole);
    msg.exec();
}

void MainWindow::onScaleChange(int idx) {
    static constexpr double values[] = {1.0, 1.5, 2.0, 2.5, 3.0};
    double newScale = values[idx];
    settings_.setScale(newScale);
    currentScale_ = newScale;
    for (int i = 0; i < 5; ++i)
        scaleActions_[i]->setChecked(i == idx);
    applyPopupStyle(newScale);
    applyDifficultySize();
    // Reset LUT cache — scale change invalidates all mappings.
    _xMap.clear();
    _yMap.clear();
    _lutKey = QSize(0, 0);
    _lutKeyH = QSize(0, 0);
    mouse_ = {};
    chordPreviewCells_.clear();
    focusPos_ = QPoint(0, 0);
    focusVisible_ = false;
    update();
}

/* === Menu — uses CLEAN labels for hit test and popup anchor === */

// Helper: compute the exact popup anchor in logical widget coordinates.
// Calls rebuildLutCache() first to ensure the LUT is current.
// Uses forwardAnchor on both axes, then qRound(device/dpr) for exact
// integer logical QPoint.
QPoint MainWindow::menuAnchor(int srcCol, int srcRow, qreal explicitDpr) {
    // Ensure LUT cache is rebuilt before computing anchors.
    rebuildLutCache(explicitDpr);

    qreal dpr = (explicitDpr > 0) ? explicitDpr : devicePixelRatioF();
    // Physical dimensions matching buildPresentation() exactly.
    int physW = qRound(qRound(clientW() * currentScale_) * dpr);
    int physH = qRound(qRound(clientH() * currentScale_) * dpr);

    if (!_xMap.empty() && !_yMap.empty()) {
        QPoint fwd = InputMapping::forwardAnchor(srcCol, srcRow,
                clientW(), clientH(),
                physW, physH,
                _xMap, _yMap);
        // Convert device coordinates to native logical via qRound once.
        return QPoint(qRound(fwd.x() / dpr), qRound(fwd.y() / dpr));
    }
    // Fallback when LUT not yet built.
    return QPoint(qRound(srcCol * currentScale_),
                  qRound(srcRow * currentScale_));
}

void MainWindow::openGameMenu() {
    openMenu_ = 0;
    if (gameMenu_) {
        auto rects = finalMenuRects();
        // DIRECT FINAL LOGICAL anchor — no menuAnchor/LUT.
        int barH = qRound(19.0 * currentScale_);
        gameMenu_->popup(mapToGlobal(QPoint(rects.game.x(), barH)));
    }
    update();
}

void MainWindow::openHelpMenu() {
    openMenu_ = 1;
    if (helpMenu_) {
        auto rects = finalMenuRects();
        // DIRECT FINAL LOGICAL anchor — no menuAnchor/LUT.
        int barH = qRound(19.0 * currentScale_);
        helpMenu_->popup(mapToGlobal(QPoint(rects.help.x(), barH)));
    }
    update();
}

bool MainWindow::isOnMenuBar(QPointF pos) const {
    if (!std::isfinite(pos.x()) || !std::isfinite(pos.y()))
        return false;
    int barH = qRound(Theme::MENUBAR_H * currentScale_);
    if (pos.x() < 0 || pos.x() >= width() || pos.y() < 0 || pos.y() >= barH)
        return false;
    return true;
}

int MainWindow::menuBarHitTest(QPointF pos) const {
    if (!isOnMenuBar(pos)) return -1;
    auto rects = finalMenuRects();
    // Half-open: x >= r.x && x < r.x+r.width, y >= r.y && y < r.y+r.height
    if (pos.x() >= rects.game.x() && pos.x() < rects.game.x() + rects.game.width() &&
        pos.y() >= rects.game.y() && pos.y() < rects.game.y() + rects.game.height()) {
        return 0;
    }
    if (pos.x() >= rects.help.x() && pos.x() < rects.help.x() + rects.help.width() &&
        pos.y() >= rects.help.y() && pos.y() < rects.help.y() + rects.help.height()) {
        return 1;
    }
    return -1;
}

int MainWindow::clientW() const { return 16 * engine_.board().cols() + 20; }
int MainWindow::clientH() const { return 16 * engine_.board().rows() + 79; }
QSize MainWindow::scaledSize() const {
    return QSize(qRound(clientW() * currentScale_), qRound(clientH() * currentScale_));
}

/* === Item 2: Input mapping — QtFast LUT-based (DPR-aware) === */
QPoint MainWindow::logicalPos(QPointF pos, qreal dpr) const {
    // Use explicit DPR if provided, otherwise window's DPR.
    if (dpr < 0) dpr = devicePixelRatioF();

    // Build/rebuild LUT if dimensions or DPR changed.
    MainWindow* mw = const_cast<MainWindow*>(this);
    if (mw->_xMap.empty() || mw->_yMap.empty()) {
        mw->rebuildLutCache(dpr);
    } else if (!qFuzzyCompare(mw->_lutDpr, dpr)) {
        // DPR changed since last LUT build — rebuild.
        mw->rebuildLutCache(dpr);
    }

    // Use the LUT lookup with DPR-aware device pixel mapping.
    auto result = InputMapping::sourcePixelAt(pos, size(), dpr, mw->_xMap, mw->_yMap);
    if (result.has_value()) {
        return result.value();
    }

    // LUT rejected the point (NaN/infinite/negative/outside) — return invalid
    // sentinel (-1,-1) instead of nominal-scale fallback which would cast
    // nonfinite values and undo the helper's reject contract.
    return QPoint(-1, -1);
}

Theme::TopPanelLayout MainWindow::topPanelLayout() const {
    return Theme::calcTopPanelLayout(clientW());
}

int MainWindow::colRowFromPoint(QPoint pt, int& outCol, int& outRow) const {
    int c = boardInnerX();
    int r = boardInnerY();
    int cols = engine_.board().cols();
    int rows = engine_.board().rows();
    QRect boardRect(c, r, 16 * cols, 16 * rows);
    if (!boardRect.contains(pt)) {
        outCol = -1; outRow = -1; return -1;
    }
    int col = (pt.x() - c) / 16;
    int row = (pt.y() - r) / 16;
    if (col >= 0 && col < cols && row >= 0 && row < rows) {
        outCol = col; outRow = row; return 0;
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

/* === Mouse === */
void MainWindow::mousePressEvent(QMouseEvent* ev) {
    openMenu_ = -1;

    // === Menu bar hit test BEFORE board conversion ===
    // Use raw event position (logical widget coords as QPointF) — no LUT.
    // All menu bar paths use finalMenuRects() via menuBarHitTest().
    {
        QPointF raw = ev->position();
        int hit = menuBarHitTest(raw);
        if (hit == 0) { openGameMenu(); return; }
        if (hit == 1) { openHelpMenu(); return; }
        // Not on any menu item in menu bar → fall through to board.
    }

    // Board area: convert via LUT
    {
        QPoint local = logicalPos(ev->position());
        if (ev->button() == Qt::LeftButton && isOnSmiley(local)) {
            engine_.setFacePressed(true);
            mouse_.smileyDown = true;
            mouse_.smileyPressPos = local;
            update(); return;
        }
        if (ev->button() == Qt::MiddleButton) {
            if (mouse_.chordActive) return;
            int col, row;
            if (colRowFromPoint(local, col, row) == 0) {
                mouse_.midButtonDown = true;
                mouse_.midButtonCol = col;
                mouse_.midButtonRow = row;
                mouse_.previewCol = col;
                mouse_.previewRow = row;
                engine_.setFacePressed(true);
                handleChordPreview(col, row);
                update();
            }
            return;
        }
        if (ev->button() == Qt::LeftButton) {
            int col, row;
            if (colRowFromPoint(local, col, row) == 0) onLeftDown(col, row);
            return;
        }
        if (ev->button() == Qt::RightButton) {
            int col, row;
            if (colRowFromPoint(local, col, row) == 0) onRightDown(col, row);
        }
    }
}

void MainWindow::mouseReleaseEvent(QMouseEvent* ev) {
    QPoint local = logicalPos(ev->position());
    if (ev->button() == Qt::LeftButton) {
        if (mouse_.smileyDown) {
            engine_.setFacePressed(false);
            mouse_.smileyDown = false;
            if (isOnSmiley(local)) newGame();
            update(); return;
        }
        int col = -1, row = -1;
        colRowFromPoint(local, col, row);
        bool inside = (col >= 0 && col < engine_.difficulty().cols &&
                       row >= 0 && row < engine_.difficulty().rows);
        if (inside && mouse_.leftDown && mouse_.rightDown && mouse_.chordActive) {
            if (col == mouse_.previewCol && row == mouse_.previewRow) {
                onLeftUp(col, row, true); return;
            }
        }
        bool sameCell = inside && mouse_.leftDown &&
                        col == mouse_.previewCol && row == mouse_.previewRow;
        onLeftUp(col, row, inside && sameCell);
        mouse_.leftDown = false;
        mouse_.previewCol = mouse_.previewRow = -1;
        if (mouse_.chordActive) {
            mouse_.chordActive = false;
            chordPreviewCells_.clear();
        }
    } else if (ev->button() == Qt::RightButton) {
        if (mouse_.leftDown && mouse_.chordActive && mouse_.rightDown) {
            int col = -1, row = -1;
            colRowFromPoint(local, col, row);
            bool inside = (col >= 0 && col < engine_.difficulty().cols &&
                           row >= 0 && row < engine_.difficulty().rows);
            if (inside && (col == mouse_.previewCol && row == mouse_.previewRow)) {
                onRightUp();
                mouse_.rightDown = false; return;
            }
            mouse_.chordActive = false;
            chordPreviewCells_.clear();
            update();
        }
        mouse_.rightDown = false;
    } else if (ev->button() == Qt::MiddleButton) {
        bool hadPress = mouse_.midButtonDown;
        int mcol = mouse_.midButtonCol;
        int mrow = mouse_.midButtonRow;
        mouse_.midButtonDown = false;
        mouse_.midButtonCol = mouse_.midButtonRow = -1;
        mouse_.previewCol = mouse_.previewRow = -1;
        chordPreviewCells_.clear();
        engine_.setFacePressed(false);
        if (hadPress) {
            int col = -1, row = -1;
            colRowFromPoint(local, col, row);
            if (col == mcol && row == mrow) onChord(mcol, mrow);
        }
        update();
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent* ev) {
    if (mouse_.leftDown && mouse_.rightDown) {
        QPoint local = logicalPos(ev->position());
        int col, row;
        if (colRowFromPoint(local, col, row) == 0) {
            mouse_.previewCol = col;
            mouse_.previewRow = row;
            handleChordPreview(col, row);
            update();
        } else if (!chordPreviewCells_.isEmpty()) {
            chordPreviewCells_.clear();
            mouse_.previewCol = mouse_.previewRow = -1;
            update();
        }
    }
}

void MainWindow::onLeftDown(int col, int row) {
    mouse_.leftDown = true;
    mouse_.previewCol = col;
    mouse_.previewRow = row;
    mouse_.globalStart = QCursor::pos();
    const Board& board = engine_.board();
    if (!board.inBounds(col, row)) return;
    const Cell& cell = board.at(col, row);
    if (mouse_.rightDown && cell.state == CellState::Revealed && cell.adjacent > 0) {
        mouse_.chordActive = true;
        mouse_.chordConsumed = false;
        handleChordPreview(col, row);
        engine_.setFacePressed(true);
        update();
        return;
    }
    engine_.setFacePressed(true);
    update();
}

void MainWindow::onRightUp() {
    if (mouse_.chordActive) {
        int col = mouse_.previewCol;
        int row = mouse_.previewRow;
        onChord(col, row);
    }
}

void MainWindow::onLeftUp(int col, int row, bool pressedInside) {
    engine_.setFacePressed(false);
    update();
    if (!pressedInside) {
        mouse_.chordActive = false;
        mouse_.previewCol = mouse_.previewRow = -1;
        chordPreviewCells_.clear();
        update();
        return;
    }
    if (mouse_.chordActive) {
        mouse_.chordActive = false;
        chordPreviewCells_.clear();
        onChord(col, row);
        return;
    }
    if (mouse_.rightDown) {
        mouse_.chordConsumed = true;
        mouse_.leftDown = mouse_.rightDown = false;
        mouse_.previewCol = mouse_.previewRow = -1;
        chordPreviewCells_.clear();
        update();
        return;
    }
    if (engine_.status() != GameStatus::Playing && engine_.status() != GameStatus::Ready) {
        mouse_.previewCol = mouse_.previewRow = -1;
        update(); return;
    }
    const Board& board = engine_.board();
    if (!board.inBounds(col, row)) {
        mouse_.previewCol = mouse_.previewRow = -1;
        return;
    }
    const Cell& cell = board.at(col, row);
    if (cell.state == CellState::Hidden) engine_.reveal(col, row);
    mouse_.previewCol = mouse_.previewRow = -1;
    chordPreviewCells_.clear();
    syncGameClockAndOutcome();
    update();
}

void MainWindow::onRightDown(int col, int row) {
    mouse_.rightDown = true;
    if (mouse_.leftDown) {
        const Board& b = engine_.board();
        if (b.inBounds(col, row)) {
            const Cell& cell = b.at(col, row);
            if (cell.state == CellState::Revealed && cell.adjacent > 0) {
                mouse_.chordActive = true;
                mouse_.chordConsumed = false;
                handleChordPreview(col, row);
            }
        }
        update();
        return;
    }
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
        if (nc.state == CellState::Hidden)
            chordPreviewCells_.append({nb.col, nb.row});
    }
}

void MainWindow::onChord(int col, int row) {
    const Board& board = engine_.board();
    bool valid = board.inBounds(col, row);
    if (valid) {
        const Cell& cell = board.at(col, row);
        valid = (cell.state == CellState::Revealed && cell.adjacent > 0 &&
                 engine_.status() == GameStatus::Playing);
    }
    if (valid) engine_.chord(col, row);
    mouse_.chordConsumed = true;
    mouse_.leftDown = false;
    mouse_.rightDown = false;
    mouse_.chordActive = false;
    mouse_.midButtonDown = false;
    mouse_.midButtonCol = mouse_.midButtonRow = -1;
    mouse_.previewCol = mouse_.previewRow = -1;
    chordPreviewCells_.clear();
    syncGameClockAndOutcome();
    update();
}

/* === Keyboard === */
void MainWindow::keyPressEvent(QKeyEvent* ev) {
    if (ev->modifiers() == Qt::AltModifier) {
        if (ev->key() == Qt::Key_G) { openGameMenu(); return; }
        if (ev->key() == Qt::Key_H) { openHelpMenu(); return; }
    }
    if (ev->key() == Qt::Key_F2) { newGame(); return; }
    if (ev->key() == Qt::Key_Left) {
        focusPos_.rx() = std::max(0, focusPos_.x() - 1);
        focusVisible_ = true; update(); return;
    } else if (ev->key() == Qt::Key_Right) {
        focusPos_.rx() = std::min(engine_.board().cols() - 1, focusPos_.x() + 1);
        focusVisible_ = true; update(); return;
    } else if (ev->key() == Qt::Key_Up) {
        focusPos_.ry() = std::max(0, focusPos_.y() - 1);
        focusVisible_ = true; update(); return;
    } else if (ev->key() == Qt::Key_Down) {
        focusPos_.ry() = std::min(engine_.board().rows() - 1, focusPos_.y() + 1);
        focusVisible_ = true; update(); return;
    } else if (ev->key() == Qt::Key_Space || ev->key() == Qt::Key_Return) {
        int col = focusPos_.x(), row = focusPos_.y();
        if (engine_.board().inBounds(col, row)) {
            if (engine_.status() == GameStatus::Ready) {
                baseSeconds_ = 0;
                playClock_.restart();
            }
            engine_.reveal(col, row);
        }
        syncGameClockAndOutcome();
        update();
        return;
    } else if (ev->key() == Qt::Key_F) {
        int col = focusPos_.x(), row = focusPos_.y();
        if (engine_.board().inBounds(col, row)) {
            engine_.toggleFlag(col, row);
            update();
        }
        return;
    }
    QWidget::keyPressEvent(ev);
}

void MainWindow::focusOutEvent(QFocusEvent*) {
    focusVisible_ = false;
    update();
}

/* === Timer / outcome === */
void MainWindow::syncGameClockAndOutcome() {
    GameStatus status = engine_.status();
    if (status == GameStatus::Playing) {
        if (!playClock_.isValid()) {
            baseSeconds_ = engine_.elapsedSeconds();
            playClock_.start();
        }
        engine_.setElapsedSeconds(baseSeconds_ + static_cast<int>(playClock_.elapsed() / 1000));
        if (!timer_->isActive()) timer_->start();
        return;
    }
    if (playClock_.isValid()) {
        int finalSecs = baseSeconds_ + static_cast<int>(playClock_.elapsed() / 1000);
        engine_.finalizeElapsed(finalSecs);
        playClock_.invalidate();
    }
    if (timer_->isActive()) timer_->stop();
    if (status == GameStatus::Won && !bestTimeRecorded_) {
        Difficulty cur;
        cur.cols = engine_.board().cols();
        cur.rows = engine_.board().rows();
        cur.mines = engine_.board().mineCount();
        const bool isPreset = (cur == Difficulty::beginner()) ||
                              (cur == Difficulty::intermediate()) ||
                              (cur == Difficulty::expert());
        if (isPreset) {
            settings_.saveBestTime(engine_.board().cols(),
                                   engine_.board().rows(),
                                   engine_.board().mineCount(),
                                   engine_.elapsedSeconds());
        }
        bestTimeRecorded_ = true;
    }
}
