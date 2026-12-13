#pragma once

#include <QString>
#include <QSettings>
#include <array>
#include "Difficulty.h"

class Settings {
public:
    // Giltiga appskalor — enda källan (meny + inställningar).
    static constexpr std::array<double, 5> kScales{1.0, 1.5, 2.0, 2.5, 3.0};

    static Settings& instance();

    // Spara / las
    Difficulty difficulty() const;
    void setDifficulty(const Difficulty& d) const;
    bool allowQuestionMarks() const;
    void setAllowQuestionMarks(bool v) const;

    // Bastida tider (las/enkel visning)
    QString bestTime(int cols, int rows, int mines) const;
    void saveBestTime(int cols, int rows, int mines, int seconds) const;

    // Hämta bästa tid för en given Difficulty (anropas från MainWindow).
    QString bestTimeForDifficulty(const Difficulty& d) const;

    // Scale: 1.0, 1.5, 2.0, 2.5, 3.0 — returns validated value.
    double scale() const;
    void setScale(double s) const;

    // Bästas tider — radera endast de tre förinställda nycklarna.
    // Returnerar true om raderingen lyckades (eller det inte fanns något att
    // radera).  Kvarlämnar alla andra nycklar (scale, difficulty, marks,
    // language, custom best times).
    bool clearBestTimes() const;

    // Check if any preset best-time keys exist.
    // Returns true if at least one of the three preset keys is present.
    bool hasBestTimePresets() const;

    // Organisation och app-namn — tillåter externa QSettings-åtkomst.
    static QString org();
    static QString app();

private:
    Settings();
    mutable QSettings qs_;
};
