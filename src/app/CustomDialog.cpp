#include "CustomDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QGroupBox>
#include <QDialogButtonBox>

CustomDialog::CustomDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Custom Game");
    setModal(true);
    setFixedSize(280, 200);

    auto* layout = new QVBoxLayout(this);

    auto* gb = new QGroupBox("Board Size", this);
    auto* gbLayout = new QVBoxLayout(gb);

    auto* row1 = new QHBoxLayout();
    row1->addWidget(new QLabel("Columns:", gb));
    colsSpin_ = new QSpinBox(gb);
    colsSpin_->setRange(9, 30);
    colsSpin_->setValue(9);
    row1->addWidget(colsSpin_);
    gbLayout->addLayout(row1);

    auto* row2 = new QHBoxLayout();
    row2->addWidget(new QLabel("Rows:", gb));
    rowsSpin_ = new QSpinBox(gb);
    rowsSpin_->setRange(9, 24);
    rowsSpin_->setValue(9);
    row2->addWidget(rowsSpin_);
    gbLayout->addLayout(row2);

    auto* row3 = new QHBoxLayout();
    row3->addWidget(new QLabel("Mines:", gb));
    minesSpin_ = new QSpinBox(gb);
    minesSpin_->setRange(1, 10);
    minesSpin_->setValue(10);
    row3->addWidget(minesSpin_);
    gbLayout->addLayout(row3);

    layout->addWidget(gb);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    layout->addWidget(btns);

    connect(btns, &QDialogButtonBox::accepted, this, &CustomDialog::onAccept);
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);

    // Koppla changes på cols/rows till mines max-värde
    connect(colsSpin_, qOverload<int>(&QSpinBox::valueChanged),
            this, &CustomDialog::updateMinesRange);
    connect(rowsSpin_, qOverload<int>(&QSpinBox::valueChanged),
            this, &CustomDialog::updateMinesRange);

    // Initialisering
    updateMinesRange();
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
