#pragma once

#include <QString>
#include <QSettings>
#include "Difficulty.h"

class Settings {
public:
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

    // Organisation och app-namn — tillåter externa QSettings-åtkomst.
    static QString org();
    static QString app();

private:
    Settings();
    mutable QSettings qs_;
};
