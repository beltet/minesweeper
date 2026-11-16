#include <QApplication>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QGuiApplication>
#include <QPainter>
#include <QScreen>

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

static Difficulty parseDifficulty(const QString &s) {
    if (s == "intermediate") return Difficulty::intermediate();
    if (s == "expert") return Difficulty::expert();
    return Difficulty::beginner();
}

static void setScreenshotState(GameEngine& engine, const Difficulty& d,
                                const QString &state, uint32_t seed) {
    engine.newGame(d);
    if (state == "fresh") return;

    // For playing/lost/won: reseeding and replaying
    {
        StdRng rng(seed);
        GameEngine workEngine(rng);
        workEngine.newGame(d);
        if (state == "playing") {
            workEngine.reveal(2, 2);
            if (workEngine.status() == GameStatus::Playing) {
                workEngine.reveal(3, 2);
                workEngine.reveal(2, 3);
            }
            if (workEngine.status() == GameStatus::Playing) {
                workEngine.toggleFlag(0, 0);
                workEngine.toggleFlag(1, 0);
            }
        } else if (state == "lost") {
            workEngine.reveal(0, 0);
            if (workEngine.status() == GameStatus::Playing) {
                const auto& b = workEngine.board();
                for (int r = 0; r < b.rows(); ++r) {
                    for (int c = 0; c < b.cols(); ++c) {
                        if (b.at(c, r).mine) {
                            workEngine.reveal(c, r);
                            if (workEngine.status() == GameStatus::Lost) goto done;
                        }
                    }
                }
            }
        } else if (state == "won") {
            workEngine.reveal(0, 0);
            const auto& b = workEngine.board();
            for (int r = 0; r < b.rows(); ++r) {
                for (int c = 0; c < b.cols(); ++c) {
                    if (!b.at(c, r).mine) {
                        workEngine.reveal(c, r);
                    }
                }
                if (workEngine.status() == GameStatus::Won) goto done;
            }
        }
        done:;
    }

    // Now replay the same sequence on the real engine (same seed)
    {
        StdRng rng(seed);
        engine.newGame(d);  // reset with same seed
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
}

int main(int argc, char* argv[]) {
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::Round);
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
        "difficulty",
        "beginner");
    QCommandLineOption stateOpt(
        QStringList{"st", "state"},
        "Initial state: fresh, playing, lost, won. Requires --screenshot.",
        "state",
        "fresh");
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

    uint32_t seed = parser.value(seedOpt).toUInt();
    Difficulty diff = parseDifficulty(parser.value(difficultyOpt));
    QString state = parser.value(stateOpt);
    QString screenshotPath = parser.value(screenshotOpt);

    if (!screenshotPath.isEmpty()) {
        // Screenshot mode: render directly to QImage using renderGame().
        Settings::instance();

        auto* rng = new StdRng(seed);
        GameEngine engine(*rng);
        setScreenshotState(engine, diff, state, seed);

        int cw = 16 * diff.cols + 20;
        int ch = 16 * diff.rows + 79;

        QImage img(cw, ch, QImage::Format_RGB32);
        img.fill(0);
        {
            QPainter p(&img);
            // OverlayState with no transient state for screenshot
            ::renderGame(p, engine, QSize(cw, ch), OverlayState{});
        }

        bool saved = img.save(screenshotPath);
        if (!saved) {
            qWarning() << "Failed to save screenshot to" << screenshotPath;
        }

        delete rng;
        return 0;
    }

    // Normal GUI mode
    Settings& settings = Settings::instance();

    auto* rng = new StdRng(seed);
    GameEngine engine(*rng);

    MainWindow mainWin(engine, settings);

    const Difficulty& d = settings.difficulty();
    mainWin.resize(16 * d.cols + 20, 16 * d.rows + 79);
    mainWin.setWindowTitle("Minesweeper");

    mainWin.show();

    return app.exec();
}
