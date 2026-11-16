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
}

Difficulty CustomDialog::difficulty() const {
    Difficulty d;
    d.cols = colsSpin_->value();
    d.rows = rowsSpin_->value();
    d.mines = minesSpin_->value();
    return d;
}
