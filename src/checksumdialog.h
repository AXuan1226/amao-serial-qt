#pragma once

#include <QDialog>
#include <array>

#include "protocol.h"

class QButtonGroup;

class ChecksumDialog : public QDialog
{
    Q_OBJECT
public:
    ChecksumDialog(const std::array<ChecksumType, 3> &methods, QWidget *parent = nullptr);

    std::array<ChecksumType, 3> methods() const;

signals:
    void methodsChanged(ChecksumType m0, ChecksumType m1, ChecksumType m2);

private:
    void onRadioToggled(int area);

    QButtonGroup *m_methodGroups[3] = {nullptr, nullptr, nullptr};
    std::array<ChecksumType, 3> m_methods{};
};
