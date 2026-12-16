#pragma once

#include <QDateTime>
#include <QDialog>
#include <QElapsedTimer>
#include <QPixmap>

class QLabel;
class QPushButton;
class QTimer;

class ClockDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ClockDialog(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private slots:
    void tick();
    void toggleCounting();
    void resetCount();
    void toggleTopMost();

private:
    QLabel *m_date = nullptr;
    QLabel *m_clock = nullptr;
    QLabel *m_startTime = nullptr;
    QLabel *m_stopTime = nullptr;
    QLabel *m_duration = nullptr;
    QPushButton *m_countBtn = nullptr;
    QPushButton *m_topBtn = nullptr;
    QTimer *m_timer = nullptr;
    QPixmap m_background;
    QElapsedTimer m_elapsed;
    bool m_running = false;
    bool m_dragging = false;
    QPoint m_dragOffset;
};
