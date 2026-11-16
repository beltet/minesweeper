#pragma once

#include <QString>
#include <QSettings>
#include "Difficulty.h"

class Settings {
public:
    static Settings& instance();

    // Spara / las
    Difficulty difficulty() const;
    void setDifficulty(const Difficulty& d);
    bool allowQuestionMarks() const;
    void setAllowQuestionMarks(bool v);

    // Bastida tider (las/enkel visning)
    QString bestTime(int cols, int rows, int mines) const;
    void saveBestTime(int cols, int rows, int mines, int seconds);

private:
    Settings();
    QSettings qs_;
    static QString org();
    static QString app();
};
