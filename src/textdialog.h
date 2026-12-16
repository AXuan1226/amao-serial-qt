#pragma once

#include <QDialog>

class QCheckBox;

void showNotesDialog(QWidget *parent);
void showAboutDialog(QWidget *parent);

class AutoChecksumHelpDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AutoChecksumHelpDialog(QWidget *parent = nullptr);
    bool dontShowAgain() const;

private:
    QCheckBox *m_check = nullptr;
};
