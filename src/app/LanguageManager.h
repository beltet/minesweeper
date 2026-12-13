#pragma once

#include <QTranslator>
#include <QSettings>
#include <QStringList>
#include <QCoreApplication>

// LanguageManager — singleton for en/sv language switching.
// Uses static tr() catalogue (no external .qm files required).
// Persists selection in QSettings. Default: English ("en").

class LanguageManager {
public:
    enum class Lang { En, Sv };

    static LanguageManager& instance();

    Lang language() const { return lang_; }

    // Set language and install/update the static translator.
    // Returns true if the language changed.
    bool setLanguage(Lang lang);

    // Translate a string using the current language.
    // Wraps QObject::tr() with explicit context "MinesweeperStrings".
    QString tr(const char* key) const;

    // Persist and load language from settings.
    void save();
    void load();

    // Language codes for validation.
    static QString code(Lang lang);

    // Localized labels for UI elements.
    struct Labels {
        QString gameMenu;
        QString helpMenu;
        QString newAction;
        QString beginner;
        QString intermediate;
        QString expert;
        QString custom;
        QString exit;
        QString marks;
        QString bestTimes;
        QString about;
        QString customTitle;
        QString boardSize;
        QString columns;
        QString rows;
        QString mines;
        QString ok;
        QString cancel;
        QString appTitle;
        QString noBestTimes;
        QString bestTimesTitle;
        QString languageMenu;
        QString langEnglish;
        QString langSwedish;
        QString scaleLabel;
        QString aboutText;
        QString aboutTitle;
        QString controlsHeader;
        QString controlReveal;
        QString controlFlag;
        QString controlNew;
        QString controlFocus;
        QString controlRevealFocus;
        QString controlFlagFocus;
        // Reset Best Times dialog strings
        QString resetBestTimesLabel;
        QString confirmResetTitle;
        QString confirmResetText;
        QString confirmResetDetail;
        QString confirmResetYes;
        QString confirmResetNo;
        QString resetError;
    };

    Labels labels() const;

private:
    LanguageManager();
    Lang lang_ = Lang::En;
};
