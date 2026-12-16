#pragma once

#include <QDialog>

class QLineEdit;
class QRadioButton;

class AdvancedDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AdvancedDialog(int currentDelayMs, QWidget *parent = nullptr);
    int delayMs() const;

protected:
    void accept() override;

private slots:
    void onCustomToggled(bool checked);

private:
    QRadioButton *m_custom = nullptr;
    QLineEdit *m_edit = nullptr;
    int m_currentDelay = 25;
    int m_selectedValue = 25;
};
