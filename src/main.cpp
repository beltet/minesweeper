#include <QApplication>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QGuiApplication>
#include <QIcon>
#include <QPainter>
#include <QScreen>
#include <limits>
#include <cstdint>

#include "core/Difficulty.h"
#include "core/Rng.h"
#include "core/GameEngine.h"
#include "ui/GameRenderer.h"
#include "ui/Theme.h"
#include "ui/Bevel.h"
#include "ui/DigitDisplay.h"
#include "ui/SmileyButton.h"
#include "ui/TilePainter.h"
#include "ui/MainWindow.h"
#include "app/Settings.h"
#include "app/LanguageManager.h"

static bool parseDifficulty(const QString &s, Difficulty &out) {
    if (s == "beginner")      { out = Difficulty::beginner();      return true; }
    if (s == "intermediate")  { out = Difficulty::intermediate();  return true; }
    if (s == "expert")        { out = Difficulty::expert();        return true; }
    return false;
}

// State-validering: inline i main() — "fresh/playing/lost/won".

static void setScreenshotState(GameEngine& engine, const Difficulty& d,
                                const QString &state, uint32_t seed) {
    engine.newGame(d);
    if (state == "fresh") return;

    // Enkel RNG på stacken — ingen heap-allokering.
    StdRng rng(seed);
    if (state == "playing") {
        engine.reveal(2, 2);
        if (engine.status() == GameStatus::Playing) {
            engine.reveal(3, 2);
            engine.reveal(2, 3);
        }
        if (engine.status() == GameStatus::Playing) {
            engine.toggleFlag(0, 0);
            engine.toggleFlag(1, 0);
        }
    } else if (state == "lost") {
        engine.reveal(0, 0);
        if (engine.status() == GameStatus::Playing) {
            const auto& b = engine.board();
            for (int r = 0; r < b.rows(); ++r) {
                for (int c = 0; c < b.cols(); ++c) {
                    if (b.at(c, r).mine) {
                        engine.reveal(c, r);
                        if (engine.status() == GameStatus::Lost) return;
                    }
                }
            }
        }
    } else if (state == "won") {
        engine.reveal(0, 0);
        const auto& b = engine.board();
        for (int r = 0; r < b.rows(); ++r) {
            for (int c = 0; c < b.cols(); ++c) {
                if (!b.at(c, r).mine) {
                    engine.reveal(c, r);
                }
            }
            if (engine.status() == GameStatus::Won) return;
        }
    }
}

int main(int argc, char* argv[]) {
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::Round);
    QGuiApplication::setDesktopFileName("minesweeper");
    QApplication app(argc, argv);

    QCommandLineParser parser;
    parser.setApplicationDescription("Minesweeper — Classic Linux Clone");
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption screenshotOpt(
        QStringList{"screenshot", "s"},
        "Take a screenshot and save to file.",
        "output.png");
    QCommandLineOption difficultyOpt(
        QStringList{"d", "difficulty"},
        "Difficulty: beginner, intermediate, expert.",
        "difficulty");
    QCommandLineOption stateOpt(
        QStringList{"st", "state"},
        "Initial state: fresh, playing, lost, won. Requires --screenshot.",
        "state");
    QCommandLineOption seedOpt(
        QStringList{"seed"},
        "Random seed for deterministic state.",
        "seed",
        "1");

    parser.addOption(screenshotOpt);
    parser.addOption(difficultyOpt);
    parser.addOption(stateOpt);
    parser.addOption(seedOpt);
    parser.process(app);

    // ---- Validera --difficulty ----
    if (!parser.value(difficultyOpt).isEmpty()) {
        Difficulty diff;
        if (!parseDifficulty(parser.value(difficultyOpt), diff)) {
            qCritical() << "Felaktigt difficulty-värde:"
                        << parser.value(difficultyOpt)
                        << "— ange beginner, intermediate eller expert.";
            return 2;
        }
    }

    // ---- Validera --state ----
    if (!parser.value(stateOpt).isEmpty()) {
        const QString& sv = parser.value(stateOpt);
        if (sv != "fresh" && sv != "playing" && sv != "lost" && sv != "won") {
            qCritical() << "Felaktigt state-värde:" << sv
                        << "— ange fresh, playing, lost eller won.";
            return 2;
        }
    }

    // ---- Validera --seed ----
    // Accepterar heltal i intervallet INT_MIN..UINT_MAX via toLongLong.
    bool seedOk = false;
    long long seedLL = parser.value(seedOpt).toLongLong(&seedOk);
    if (!seedOk || seedLL < static_cast<long long>(std::numeric_limits<int32_t>::min()) ||
        seedLL > static_cast<long long>(std::numeric_limits<uint32_t>::max())) {
        qCritical() << "Felaktigt seed-värde:" << parser.value(seedOpt)
                    << "— ange ett heltal i intervallet "
                    << std::numeric_limits<int32_t>::min() << ".."
                    << std::numeric_limits<uint32_t>::max() << ".";
        return 2;
    }
    uint32_t seed = static_cast<uint32_t>(seedLL);

    QString screenshotPath = parser.value(screenshotOpt);

    if (!screenshotPath.isEmpty()) {
        // Screenshot mode: render direkt till QImage via renderGame().
        Settings::instance();

        Difficulty diff;
        parseDifficulty(parser.value(difficultyOpt), diff);

        // RNG på stacken — ingen heap, ingen ägarlek.
        StdRng rng(seed);
        GameEngine engine(rng);
        setScreenshotState(engine, diff, parser.value(stateOpt), seed);

        int cw = 16 * diff.cols + 20;
        int ch = 16 * diff.rows + 79;

        QImage img(cw, ch, QImage::Format_RGB32);
        img.fill(0);
        {
            QPainter p(&img);
            // OverlayState utan transient state för skärmbild.
            ::renderGame(p, engine, QSize(cw, ch), OverlayState{});
        }

        if (!img.save(screenshotPath)) {
            qCritical() << "Misslyckades att spara skärmbild till:" << screenshotPath;
            return 1;
        }
        return 0;
    }

    // Normal GUI-läge
    Settings& settings = Settings::instance();

    // Load saved language (persists ui/language in QSettings)
    LanguageManager::instance().load();

    // Stack-allocated RNG — ingen heap, ingen ägarlek.
    StdRng rng(seed);
    GameEngine engine(rng);

    MainWindow mainWin(engine, settings);

    // Item D: Use user-provided minesweeper.png (generated size variants in QRC).
    // Each size variant is embedded as user_N alias.
    QIcon appIcon;
    for (int sz : {16, 32, 48, 64, 128, 256}) {
        QString alias = QString(":/user_%1").arg(sz);
        appIcon.addFile(alias);
    }
    if (appIcon.availableSizes().isEmpty()) {
        // Fallback: use old generated icon if user icon not embedded.
        appIcon = QIcon(":/icon_64");
    }
    // Use localized app title from LanguageManager
    mainWin.setWindowTitle(LanguageManager::instance().labels().appTitle);
    mainWin.setWindowIcon(appIcon);

    mainWin.show();

    return app.exec();
}
