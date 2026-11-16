#pragma once

#include <QDialog>
#include <QSpinBox>
#include "Difficulty.h"

class CustomDialog : public QDialog {
    Q_OBJECT
public:
    explicit CustomDialog(QWidget* parent = nullptr);

    void setCurrent(const Difficulty& d);
    Difficulty difficulty() const;

private slots:
    void onAccept();
    void updateMinesRange();

private:
    QSpinBox* colsSpin_;
    QSpinBox* rowsSpin_;
    QSpinBox* minesSpin_;
};
