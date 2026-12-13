#include "Settings.h"

Settings::Settings()
    : qs_(Settings::org(), Settings::app()) {}

Settings& Settings::instance() {
    static Settings s;
    return s;
}

Difficulty Settings::difficulty() const {
    qs_.sync();
    int c = qs_.value("difficulty/cols", 9).toInt();
    int r = qs_.value("difficulty/rows", 9).toInt();
    int m = qs_.value("difficulty/mines", 10).toInt();
    Difficulty d; d.cols = c; d.rows = r; d.mines = m;
    if (!d.isValid()) {
        // Korrigera ogiltiga värden till beginner och skriv tillbaka
        Difficulty def = Difficulty::beginner();
        d = def;
        setDifficulty(d);
    }
    return d;
}

void Settings::setDifficulty(const Difficulty& d) const {
    qs_.setValue("difficulty/cols", d.cols);
    qs_.setValue("difficulty/rows", d.rows);
    qs_.setValue("difficulty/mines", d.mines);
}

bool Settings::allowQuestionMarks() const {
    qs_.sync();
    return qs_.value("marks/question", true).toBool();
}

void Settings::setAllowQuestionMarks(bool v) const {
    qs_.setValue("marks/question", v);
}

QString Settings::bestTime(int cols, int rows, int mines) const {
    qs_.sync();
    QString key = QString("best/%1x%2x%3").arg(cols).arg(rows).arg(mines);
    int t = qs_.value(key, -1).toInt();
    if (t < 0) return QString();
    return QString("%1 s").arg(t);
}

void Settings::saveBestTime(int cols, int rows, int mines, int seconds) const {
    QString key = QString("best/%1x%2x%3").arg(cols).arg(rows).arg(mines);
    int current = qs_.value(key, -1).toInt();
    if (current < 0 || seconds < current) {
        qs_.setValue(key, seconds);
    }
}

QString Settings::bestTimeForDifficulty(const Difficulty& d) const {
    return bestTime(d.cols, d.rows, d.mines);
}

// ---------------------------------------------------------------------------
// clearBestTimes — remove ONLY the three preset best-* keys.
// Preset keys: best/9x9x10, best/16x16x40, best/30x16x99
// All other keys (custom boards, ui/*, difficulty/*, marks/*) are untouched.
// ---------------------------------------------------------------------------
bool Settings::clearBestTimes() const {
    static const QStringList presetKeys = {
        "best/9x9x10",    // Beginner
        "best/16x16x40",  // Intermediate
        "best/30x16x99",  // Expert
    };
    bool hadAny = false;
    qs_.sync();
    for (const auto& k : presetKeys) {
        if (qs_.contains(k)) {
            qs_.remove(k);
            hadAny = true;
        }
    }
    qs_.sync();
    // Return true on success (even if nothing was present — idempotent).
    return qs_.status() == QSettings::NoError;
}

// ---------------------------------------------------------------------------
// hasBestTimePresets — true if any of the three preset best-time keys exist.
// ---------------------------------------------------------------------------
bool Settings::hasBestTimePresets() const {
    qs_.sync();
    static const QStringList presetKeys = {
        "best/9x9x10", "best/16x16x40", "best/30x16x99",
    };
    for (const auto& k : presetKeys) {
        if (qs_.contains(k)) return true;
    }
    return false;
}

// Valid scale values
static constexpr double VALID_SCALES[] = {1.0, 1.5, 2.0, 2.5, 3.0};

static double clampScale(double s) {
    for (double v : VALID_SCALES) {
        if (s == v) return v;
    }
    return 1.0; // invalid → 1x
}

double Settings::scale() const {
    qs_.sync();
    double s = qs_.value("ui/scale", 1.0).toDouble();
    return clampScale(s);
}

void Settings::setScale(double s) const {
    qs_.setValue("ui/scale", clampScale(s));
}

QString Settings::org() {
    return "AgentTeam";
}

QString Settings::app() {
    return "Minesweeper";
}
