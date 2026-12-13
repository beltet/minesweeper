#include "LanguageManager.h"
#include "Settings.h"
#include <QMap>

// ---- Static translation catalogue ----
// Keys are English strings; values are Swedish translations.
// This avoids needing Qt lupdate/lrelease tools.
static QMap<QString, QString> sv_catalogue() {
    QMap<QString, QString> m;
    m["&Game"] = "&Spel";
    m["&Help"] = "&Hjälp";
    m["&New"] = "&Nytt";
    m["&Beginner"] = "&Nybörjare";
    m["&Intermediate"] = "&Medel";
    m["&Expert"] = "&Expert";
    m["C&ustom..."] = "&Anpassat...";
    m["E&xit"] = "Av&sluta";
    m["Ma&rks (?)"] = "&Markeringar (?)";
    m["Best &Times..."] = "&Bästa tider...";
    m["&About"] = "&Om";
    m["Reset Best Times..."] = "&Återställ bästa tider…";
    m["Confirm Reset"] = "Bekräfta återställning";
    m["Reset all best times for the three preset difficulties?"] = "Återställa alla bästa tider för de tre förinställda svårighetsgraderna?";
    m["This action is irreversible and will only affect preset records, not custom board times."] = "Denna åtgärd är oåterkallelig och påverkar endast förinställda resultat, inte anpassade brädor.";
    m["Reset"] = "Återställ";
    m["Cancel"] = "Avbryt";
    m["Error saving settings."] = "Det gick inte att spara inställningarna.";
    m["Custom Game"] = "Anpassat spel";
    m["Board Size"] = "Brädstorlek";
    m["Columns:"] = "Kolumner:";
    m["Rows:"] = "Rader:";
    m["Mines:"] = "Minor:";
    m["Ok"] = "Ok";
    m["Cancel"] = "Avbryt";
    m["Minesweeper"] = "Minröjning";
    m["No best times saved."] = "Inga bästa tider sparade.";
    m["Best Times"] = "Bästa tider";
    m["&Language"] = "&Språk";
    m["English"] = "English";
    m["Svenska"] = "Svenska";
    m["Scale"] = "Skalning";
    m["About Minesweeper"] = "Om Minröjning";
    m["AboutTitle"] = "Om Minröjning";

    // Full About HTML — complete body in Swedish, English controls
    m["<b>Minesweeper</b><br>"
       "C++20 + Qt6 Widgets<br>"
       "A faithful Linux clone of the classic Windows Minesweeper.<br><br>"
       "<b>Controls</b><br>"
       "Left click — Reveal cell<br>"
       "Right click — Toggle flag/question<br>"
       "F2 — New game<br>"
       "Arrow keys — Move focus<br>"
       "Space/Enter — Reveal focused cell<br>"
       "F — Toggle flag on focused cell"]
         = "<b>Minröjning</b><br>"
           "C++20 + Qt6 Widgets<br>"
           "En trogen Linux-klon av klassiska Windows Minröjning.<br><br>"
           "<b>Tangenter</b><br>"
           "Vänsterklick — Öppna ruta<br>"
           "Högerklick — Växla flagg/fråga<br>"
           "F2 — Nytt spel<br>"
           "Piltangenter — Flytta fokus<br>"
           "Mellanslag/Enter — Öppna fokuserad ruta<br>"
           "F — Växla flagg på fokuserad ruta";
    return m;
}

static QString tr_sv(const char* key) {
    static const auto catalogue = sv_catalogue();
    auto it = catalogue.find(key);
    if (it != catalogue.end()) return it.value();
    return QString::fromUtf8(key);  // fallback to English
}

LanguageManager::LanguageManager() {
    load();
}

LanguageManager& LanguageManager::instance() {
    static LanguageManager s;
    return s;
}

QString LanguageManager::code(Lang lang) {
    switch (lang) {
        case Lang::Sv: return "sv";
        case Lang::En: default: return "en";
    }
}

void LanguageManager::load() {
    QSettings qs(Settings::org(), Settings::app());
    qs.sync();
    QString saved = qs.value("ui/language", "en").toString();
    if (saved == "sv") {
        lang_ = Lang::Sv;
    } else {
        lang_ = Lang::En;
    }
}

void LanguageManager::save() {
    QSettings qs(Settings::org(), Settings::app());
    qs.setValue("ui/language", code(lang_));
}

bool LanguageManager::setLanguage(Lang lang) {
    if (lang == lang_) return false;
    lang_ = lang;
    save();
    // Reinstall translator on the application
    QCoreApplication::installTranslator(nullptr);  // remove any old
    // Our static tr() doesn't use QTranslator; we just update the catalogue
    return true;
}

QString LanguageManager::tr(const char* key) const {
    if (lang_ == Lang::Sv) return tr_sv(key);
    return QString::fromUtf8(key);  // English
}

LanguageManager::Labels LanguageManager::labels() const {
    Labels l;
    // Use the tr() helper with each key
    l.gameMenu = tr("&Game");
    l.helpMenu = tr("&Help");
    l.newAction = tr("&New");
    l.beginner = tr("&Beginner");
    l.intermediate = tr("&Intermediate");
    l.expert = tr("&Expert");
    l.custom = tr("C&ustom...");
    l.exit = tr("E&xit");
    l.marks = tr("Ma&rks (?)");
    l.bestTimes = tr("Best &Times...");
    l.about = tr("&About");
    l.customTitle = tr("Custom Game");
    l.boardSize = tr("Board Size");
    l.columns = tr("Columns:");
    l.rows = tr("Rows:");
    l.mines = tr("Mines:");
    l.ok = tr("Ok");
    l.cancel = tr("Cancel");
    l.appTitle = tr("Minesweeper");
    l.noBestTimes = tr("No best times saved.");
    l.bestTimesTitle = tr("Best Times");
    l.languageMenu = tr("&Language");
    l.langEnglish = tr("English");
    l.langSwedish = tr("Svenska");
    l.scaleLabel = tr("Scale");
    l.aboutTitle = (lang_ == Lang::Sv) ? tr_sv("AboutTitle") : QString::fromUtf8("About Minesweeper");
    l.aboutText = tr("<b>Minesweeper</b><br>"
        "C++20 + Qt6 Widgets<br>"
        "A faithful Linux clone of the classic Windows Minesweeper.<br><br>"
        "<b>Controls</b><br>"
        "Left click — Reveal cell<br>"
        "Right click — Toggle flag/question<br>"
        "F2 — New game<br>"
        "Arrow keys — Move focus<br>"
        "Space/Enter — Reveal focused cell<br>"
        "F — Toggle flag on focused cell");
    l.controlsHeader = tr("Controls:");
    l.controlReveal = tr("Left click — Reveal cell");
    l.controlFlag = tr("Right click — Toggle flag/question");
    l.controlNew = tr("F2 — New game");
    l.controlFocus = tr("Arrow keys — Move focus");
    l.controlRevealFocus = tr("Space/Enter — Reveal focused cell");
    l.controlFlagFocus = tr("F — Toggle flag on focused cell");
    l.resetBestTimesLabel = tr("Reset Best Times...");
    l.confirmResetTitle = tr("Confirm Reset");
    l.confirmResetText = tr("Reset all best times for the three preset difficulties?");
    l.confirmResetDetail = tr("This action is irreversible and will only affect preset records, not custom board times.");
    l.confirmResetYes = tr("Reset");
    l.confirmResetNo = tr("Cancel");
    l.resetError = tr("Error saving settings.");
    return l;
}
