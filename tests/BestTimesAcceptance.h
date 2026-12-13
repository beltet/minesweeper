#pragma once
// Copy beside test_fixes.cpp; include before TestFixes. GUI thread only.
// PRECONDITION: test environment/profile isolation configured before QApplication.
// ADAPTED: detects QDialog + button roles (not QMessageBox) for ResetConfirmationDialog.
#include <QtWidgets>
#include <QtTest>
#include <functional>
#include <memory>
#include "MainWindow.h"
#include "LanguageManager.h"
#include "Rng.h"

enum class BestTimesStep {
    EnterCancel, EscapeCancel, CloseCancel, ClickCancel, Reset,
    // Forced-reset helpers: explicitly focus Reset button THEN send key.
    // Must NOT be combined with normal EnterCancel — they are independent
    // tests that verify focus-reset → key delivery preserves records.
    ForcedResetEnter, ForcedResetKeypadEnter
};

inline QMap<QString, QVariant> bestTimesSettingsSnapshot() {
    QSettings q(Settings::org(), Settings::app());
    q.sync();
    QMap<QString, QVariant> result;
    for (const QString& key : q.allKeys()) result[key] = q.value(key);
    return result;
}

inline QStringList driveBestTimes(MainWindow& window,
                                 const LanguageManager::Labels& labels,
                                 const QList<BestTimesStep>& steps) {
    QStringList errors;
    QObject context; // Owns every queued callback; outlives both nested exec() calls.
    QPointer<QDialog> original;
    QPointer<QPushButton> reset, ok;
    QTimer watchdog;
    watchdog.setSingleShot(true);
    int stepIndex = 0;
    bool completed = false;
    auto require = [&](bool value, const QString& message) {
        if (!value) errors.append(message);
        return value;
    };
    auto abort = [&]() {
        auto* active = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        if (active && active != original) QTest::keyClick(active, Qt::Key_Escape);
        if (original && original->isVisible()) {
            if (ok) ok->click();
            else original->reject();
        } // Recovery only; never counted as successful cancellation.
    };
    QObject::connect(&watchdog, &QTimer::timeout, &context, [&]() {
        errors.append("3s watchdog: modal driver did not finish");
        abort();
    });
    auto expected = bestTimesSettingsSnapshot();
    std::function<void()> next;
    next = [&]() {
        if (!errors.isEmpty()) { abort(); return; }
        if (stepIndex == steps.size()) {
            completed = true;
            ok->click(); // Close original BEFORE showBestTimes() can return.
            return;
        }
        const BestTimesStep step = steps[stepIndex++];
        if (!require(original && original->isVisible() && reset && reset->isEnabled(),
                     "original dialog/reset unavailable for next interaction")) {
            abort(); return;
        }
        auto answered = std::make_shared<bool>(false);
        // Install the nested-modal responder BEFORE reset->click() enters exec().
        // Delay lets production's queued post-show default/focus assignment run first.
        QTimer::singleShot(40, &context, [&, step, answered]() {
            // Detect QDialog (ResetConfirmationDialog) not QMessageBox
            auto* confirmDlg = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (!require(confirmDlg != nullptr, "confirmation QDialog not active")) {
                abort(); return;
            }
            QPushButton *cancel = nullptr, *destructive = nullptr;
            QDialogButtonBox* btnBox = confirmDlg->findChild<QDialogButtonBox*>();
            if (!require(btnBox != nullptr, "confirmation QDialog has no button box")) {
                abort(); return;
            }
            for (auto* button : btnBox->buttons()) {
                if (button->text() == labels.confirmResetNo)
                    cancel = qobject_cast<QPushButton*>(button);
                if (button->text() == labels.confirmResetYes)
                    destructive = qobject_cast<QPushButton*>(button);
            }
            if (!require(cancel && destructive && btnBox->buttons().size() == 2,
                         "expected two exact localized confirmation buttons")) {
                abort(); return;
            }
            require(btnBox->buttonRole(cancel) == QDialogButtonBox::RejectRole,
                    "Cancel must have RejectRole");
            require(btnBox->buttonRole(destructive) == QDialogButtonBox::ResetRole,
                    "Reset must have ResetRole");
            // Strict focus check: focusWidget must be non-null, be cancel, or
            // be a descendant of cancel. The autoDefault-false fallback is NOT
            // a focus proof — both buttons can have autoDefault==false while
            // focus is on an unrelated widget.
            {
                QWidget* fw = QApplication::focusWidget();
                bool focusOk = (fw == cancel) || (fw && fw->parent() == cancel);
                require(focusOk,
                        qPrintable(QString("Cancel must have focus priority "
                                           "(safety policy), focusWidget=%1")
                                       .arg(fw ? fw->objectName() : "null")));
            }
            require(cancel->isDefault() || cancel->hasFocus(),
                    "Cancel must be default or have focus");
            require(!destructive->autoDefault(), "Reset must not become auto-default");
            *answered = true;
            switch (step) {
            case BestTimesStep::EnterCancel: QTest::keyClick(confirmDlg, Qt::Key_Return); break;
            case BestTimesStep::EscapeCancel: QTest::keyClick(confirmDlg, Qt::Key_Escape); break;
            case BestTimesStep::CloseCancel:
                require(confirmDlg->close(), "confirmation close request rejected"); break;
            case BestTimesStep::ClickCancel: cancel->click(); break;
            case BestTimesStep::Reset: destructive->click(); break;
            case BestTimesStep::ForcedResetEnter:
                // Focus the confirmation dialog's Reset (destructive) button,
                // verify focus, then deliver Return to the focused button.
                destructive->setFocus();
                QTRY_VERIFY(QApplication::focusWidget() == destructive);
                QTest::keyClick(destructive, Qt::Key_Return);
                QTest::qWait(100);
                break;
            case BestTimesStep::ForcedResetKeypadEnter:
                // Focus the confirmation dialog's Reset (destructive) button,
                // verify focus, then deliver KeypadEnter to the focused button.
                destructive->setFocus();
                QTRY_VERIFY(QApplication::focusWidget() == destructive);
                QTest::keyClick(destructive, Qt::Key_Enter);
                QTest::qWait(100);
                break;
            }
        });
        reset->click(); // Synchronous nested exec; GUI event loop dispatches timer above.
        require(*answered, "confirmation was not answered by the scheduled UI action");
        require(original && original->isVisible() &&
                QApplication::activeModalWidget() == original,
                "same original BestTimes dialog must remain active");
        if (step == BestTimesStep::Reset) {
            for (const QString& key : {QString("best/9x9x10"), QString("best/16x16x40"),
                                       QString("best/30x16x99")}) expected.remove(key);
            auto* body = original ? original->findChild<QLabel*>("bestTimesBodyLabel") : nullptr;
            require(body && body->text() == labels.noBestTimes, "body not refreshed empty");
            require(reset && !reset->isEnabled(), "Reset not disabled after clear");
        }
        require(bestTimesSettingsSnapshot() == expected,
                "settings differ from cancellation/three-key-only reset expectation");
        // Avoid recursive nesting of the next confirmation in the old callback.
        QTimer::singleShot(0, &context, next);
    };
    QTimer::singleShot(0, &context, [&]() {
        original = window.findChild<QDialog*>("BestTimesDialog");
        auto* box = original ? original->findChild<QDialogButtonBox*>("bestTimesButtonBox") : nullptr;
        if (!require(original && box, "BestTimes dialog/button box not found")) {
            abort(); return;
        }
        for (auto* button : box->buttons()) {
            if (box->buttonRole(button) == QDialogButtonBox::ResetRole)
                reset = qobject_cast<QPushButton*>(button);
            if (box->buttonRole(button) == QDialogButtonBox::AcceptRole)
                ok = qobject_cast<QPushButton*>(button);
        }
        if (!require(reset && ok, "BestTimes Reset/OK buttons missing")) {
            abort(); return;
        }
        next();
    });
    watchdog.start(3000);
    require(QMetaObject::invokeMethod(&window, "showBestTimes", Qt::DirectConnection),
            "cannot invoke existing BestTimes slot");
    watchdog.stop();
    require(completed, "driver did not close original dialog with OK");
    require(original.isNull(), "stack-owned BestTimes dialog survived slot return");
    return errors;
}

inline QStringList bestTimesAcceptanceCase(LanguageManager::Lang language,
                                          const QList<BestTimesStep>& steps) {
    auto& lang = LanguageManager::instance();
    const auto savedLanguage = lang.language();
    lang.setLanguage(language);
    auto& settings = Settings::instance();
    settings.setDifficulty(Difficulty::beginner());
    settings.setScale(1.5);
    settings.setAllowQuestionMarks(false);
    StdRng rng(42);
    GameEngine engine(rng);
    MainWindow window(engine, settings);
    window.show();
    QTest::qWait(40);
    QSettings q(Settings::org(), Settings::app());
    q.setValue("best/9x9x10", 7);
    q.setValue("best/16x16x40", 15);
    q.setValue("best/30x16x99", 22);
    q.setValue("best/20x20x40", 33);
    q.setValue("acceptance/sentinel", "preserved");
    q.sync();
    auto errors = driveBestTimes(window, lang.labels(), steps);
    lang.setLanguage(savedLanguage);
    return errors;
}
