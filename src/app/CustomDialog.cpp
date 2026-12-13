#include "CustomDialog.h"
#include "LanguageManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QGroupBox>
#include <QDialogButtonBox>
#include <QAbstractButton>

CustomDialog::CustomDialog(QWidget* parent)
    : QDialog(parent)
{
    auto& lang = LanguageManager::instance();
    auto l = lang.labels();
    setWindowTitle(l.customTitle);
    setModal(true);
    setFixedSize(300, 200);

    auto* layout = new QVBoxLayout(this);

    gb_ = new QGroupBox(l.boardSize, this);
    auto* gbLayout = new QVBoxLayout(gb_);

    auto* row1 = new QHBoxLayout();
    labelCols_ = new QLabel(l.columns, gb_);
    row1->addWidget(labelCols_);
    colsSpin_ = new QSpinBox(gb_);
    colsSpin_->setRange(9, 64);
    colsSpin_->setValue(9);
    row1->addWidget(colsSpin_);
    gbLayout->addLayout(row1);

    auto* row2 = new QHBoxLayout();
    labelRows_ = new QLabel(l.rows, gb_);
    row2->addWidget(labelRows_);
    rowsSpin_ = new QSpinBox(gb_);
    rowsSpin_->setRange(9, 64);
    rowsSpin_->setValue(9);
    row2->addWidget(rowsSpin_);
    gbLayout->addLayout(row2);

    auto* row3 = new QHBoxLayout();
    labelMines_ = new QLabel(l.mines, gb_);
    row3->addWidget(labelMines_);
    minesSpin_ = new QSpinBox(gb_);
    minesSpin_->setRange(1, 10);
    minesSpin_->setValue(10);
    row3->addWidget(minesSpin_);
    gbLayout->addLayout(row3);

    layout->addWidget(gb_);

    btnBox_ = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    layout->addWidget(btnBox_);

    connect(btnBox_, &QDialogButtonBox::accepted, this, &CustomDialog::onAccept);
    connect(btnBox_, &QDialogButtonBox::rejected, this, &QDialog::reject);

    // Koppla changes på cols/rows till mines max-värde
    connect(colsSpin_, qOverload<int>(&QSpinBox::valueChanged),
            this, &CustomDialog::updateMinesRange);
    connect(rowsSpin_, qOverload<int>(&QSpinBox::valueChanged),
            this, &CustomDialog::updateMinesRange);

    // Initialisering
    updateMinesRange();

    // Localize standard buttons on first construction (QDialogButtonBox
    // creates English Ok/Cancel by default; updateLanguage sets correct text)
    updateLanguage();
}

void CustomDialog::updateMinesRange() {
    int cols = colsSpin_->value();
    int rows = rowsSpin_->value();
    int maxMines = cols * rows - 9;  // minst 9 skyddsceller
    if (maxMines < 1) maxMines = 1;
    int current = minesSpin_->value();
    minesSpin_->setRange(1, maxMines);
    // Behåll nuvarande värde om det är inom nytt intervall, annars sätt till max
    if (current > maxMines) {
        minesSpin_->setValue(maxMines);
    }
}

void CustomDialog::onAccept() {
    Difficulty d = difficulty();
    if (!d.isValid()) {
        // Invalid — reject silently
        return;
    }
    QDialog::accept();
}

void CustomDialog::setCurrent(const Difficulty& d) {
    colsSpin_->setValue(d.cols);
    rowsSpin_->setValue(d.rows);
    minesSpin_->setValue(d.mines);
    updateMinesRange();
}

Difficulty CustomDialog::difficulty() const {
    Difficulty d;
    d.cols = colsSpin_->value();
    d.rows = rowsSpin_->value();
    d.mines = minesSpin_->value();
    return d;
}

void CustomDialog::updateLanguage() {
    auto& lang = LanguageManager::instance();
    auto l = lang.labels();
    setWindowTitle(l.customTitle);
    gb_->setTitle(l.boardSize);
    if (labelCols_) labelCols_->setText(l.columns);
    if (labelRows_) labelRows_->setText(l.rows);
    if (labelMines_) labelMines_->setText(l.mines);
    // DialogButtonBox standard buttons localize automatically via
    // QTranslator if installed, but we set explicit text here for consistency.
    for (QAbstractButton* btn : btnBox_->buttons()) {
        QDialogButtonBox::ButtonRole role = btnBox_->buttonRole(btn);
        if (role == QDialogButtonBox::AcceptRole) btn->setText(l.ok);
        else if (role == QDialogButtonBox::RejectRole) btn->setText(l.cancel);
    }
}
