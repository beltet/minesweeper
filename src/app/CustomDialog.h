#pragma once

#include <QDialog>
#include <QSpinBox>
#include <QLabel>
#include <QDialogButtonBox>
#include <QGroupBox>
#include "Difficulty.h"

class TestUI;
class TestFixes;

class CustomDialog : public QDialog {
    Q_OBJECT
    friend class TestUI;
    friend class TestFixes;
public:
    explicit CustomDialog(QWidget* parent = nullptr);

    void setCurrent(const Difficulty& d);
    Difficulty difficulty() const;
    void updateLanguage();  // Item C: refresh labels for language switch

private slots:
    void onAccept();
    void updateMinesRange();

private:
    QSpinBox* colsSpin_ = nullptr;
    QSpinBox* rowsSpin_ = nullptr;
    QSpinBox* minesSpin_ = nullptr;
    QLabel* labelCols_ = nullptr;
    QLabel* labelRows_ = nullptr;
    QLabel* labelMines_ = nullptr;
    QDialogButtonBox* btnBox_ = nullptr;
    QGroupBox* gb_ = nullptr;
};
