#pragma once

#include <QMainWindow>
#include <QSerialPort>
#include <QVector>
#include <QRect>
#include <QColor>

#include "protocol.h"

class QCheckBox;
class QComboBox;
class QEvent;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QRadioButton;
class QTextEdit;
class QTimer;
class QWidget;
class ChecksumDialog;
class ClockDialog;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct SendArea
    {
        QPlainTextEdit *input = nullptr;
        QPushButton *sendBtn = nullptr;
        QPushButton *clearBtn = nullptr;
        QPushButton *openFileBtn = nullptr;
        QCheckBox *hexCheck = nullptr;
        QCheckBox *timerCheck = nullptr;
        QLineEdit *timerEdit = nullptr;
        QCheckBox *autoAddCheck = nullptr;
        QLineEdit *startEdit = nullptr;
        QLineEdit *stepEdit = nullptr;
        QPushButton *checksumBtn = nullptr;
        QTimer *timer = nullptr;
        QString filePath;
    };

    struct AnchorEntry
    {
        QWidget *widget = nullptr;
        QRect base;
        bool left = true;
        bool top = true;
        bool right = false;
        bool bottom = false;
    };

    struct LoadedSettings
    {
        int portIndex = 0;
        int baudIndex = 6;
        int dataBitsIndex = 0;
        int parityIndex = 0;
        int stopBitsIndex = 0;
        bool hexReceive = true;
        bool noDate = false;
        bool noTime = false;
        bool onlyData = false;
        bool noSendDisplay = false;
        bool autoClear = true;
        bool syncHighlight = true;
        bool autoParity = false;
        int order = 0;
        QString savePath;
        int receiveDelay = 25;
        bool helpNoHelp = false;
        bool areaHex[3] = {true, true, true};
        QString areaTimer[3] = {QStringLiteral("1000"), QStringLiteral("500"), QStringLiteral("1000")};
        ChecksumType areaMethod[3] = {ChecksumType::Sum, ChecksumType::Sum, ChecksumType::Sum};
        bool areaAutoAdd[3] = {false, false, false};
        QString areaStart[3] = {QStringLiteral("1"), QStringLiteral("1"), QStringLiteral("1")};
        QString areaStep[3] = {QStringLiteral("1"), QStringLiteral("1"), QStringLiteral("1")};
        int areaCycle[3] = {1, 1, 1};
        QString areaInput[3];
        QString areaFile[3];
    };

    void buildUi();
    void buildSerialGroup();
    void buildChecksumGroup();
    void buildDataGroup();
    void buildDisplay();
    void buildSendAreas();
    void buildBottomRow();
    void connectSignals();
    void loadSettings();
    void saveSettings();
    bool loadLegacySettings(LoadedSettings &s) const;
    void applySettings(const LoadedSettings &s);
    void syncUiState();
    void updateChecksumButtons();

    void place(QWidget *w, int x, int y, int ww, int hh,
               bool left = true, bool top = true, bool right = false, bool bottom = false);
    void layoutAnchors();

    void toggleSerial();
    void onSerialConfigChanged();
    void onSerialError(QSerialPort::SerialPortError error);
    void updateSerialUi();
    void onReadyRead();
    void processPendingReceive();

    void toggleHexReceive();
    void onFilterChanged();
    void findNext();
    void clearDisplay();
    void clearCounters();
    void clearAll();
    void togglePause();
    void updatePauseUi();
    void toggleTopMost();
    void updateSaveUi();
    void setSaving(bool on);
    void chooseSavePath();
    void saveDisplayAs();
    void saveLine(const QString &line);
    void appendDisplayLine(const QString &line, bool isSend);
    void updateExtraSelections();
    QString timestampPrefix(bool isSend) const;
    void updateCounters();
    void updateStartByteClamp(int index);

    void requestSend(int index);
    bool sendArea(int index, bool fromTimer);
    void updateSendAreaState(int index);
    void updateTimerState(int index);
    void chooseSendFile(int index);
    void appendChecksum(int index);
    void openChecksumDialog();
    void openAdvancedDialog();
    void openClockDialog();
    void openNotes();

    ChecksumType currentMethod(int index) const;
    ChecksumOrder currentOrder() const;

    QWidget *m_central = nullptr;
    QVector<AnchorEntry> m_anchors;

    QSerialPort *m_serial = nullptr;
    QComboBox *m_portCombo = nullptr;
    QComboBox *m_baudCombo = nullptr;
    QComboBox *m_dataBitsCombo = nullptr;
    QComboBox *m_parityCombo = nullptr;
    QComboBox *m_stopBitsCombo = nullptr;
    QPushButton *m_openBtn = nullptr;
    QLabel *m_statusDot = nullptr;
    QPushButton *m_exitBtn = nullptr;
    QPushButton *m_aboutBtn = nullptr;
    QPushButton *m_advancedBtn = nullptr;
    QPushButton *m_clockBtn = nullptr;

    QRadioButton *m_parityLowByte = nullptr;
    QRadioButton *m_parityLowHigh = nullptr;
    QRadioButton *m_parityHighLow = nullptr;
    QPushButton *m_moreParityBtn = nullptr;

    QPushButton *m_pauseBtn = nullptr;
    QLabel *m_frameCountLabel = nullptr;
    QLabel *m_byteCountLabel = nullptr;
    QLabel *m_sendFrameLabel = nullptr;
    QLabel *m_sendByteLabel = nullptr;
    QPushButton *m_clearDataBtn = nullptr;
    QPushButton *m_clearCountBtn = nullptr;
    QCheckBox *m_autoClearCheck = nullptr;
    QLineEdit *m_filterEdit = nullptr;
    QPushButton *m_clearFilterBtn = nullptr;
    QCheckBox *m_syncHighlightCheck = nullptr;
    QPushButton *m_findBtn = nullptr;
    QPushButton *m_saveBtn = nullptr;
    QPushButton *m_changeSavePathBtn = nullptr;
    QLineEdit *m_savePathEdit = nullptr;
    QPushButton *m_hexRecvBtn = nullptr;

    QTextEdit *m_display = nullptr;
    QLabel *m_linkLabel1 = nullptr;
    QLabel *m_linkLabel2 = nullptr;
    QCheckBox *m_autoParityCheck = nullptr;
    QLabel *m_hexFormatLabel = nullptr;
    QCheckBox *m_noSendDisplayCheck = nullptr;
    QCheckBox *m_noDateCheck = nullptr;
    QCheckBox *m_noTimeCheck = nullptr;
    QCheckBox *m_onlyDataCheck = nullptr;
    QLabel *m_hintLabel20 = nullptr;
    QLabel *m_hintLabel22 = nullptr;
    QRadioButton *m_cycleRadios[4] = {nullptr, nullptr, nullptr, nullptr};
    QLabel *m_hintLabel21 = nullptr;
    QCheckBox *m_realTimeCheck = nullptr;

    SendArea m_areas[3];
    ChecksumType m_methods[3] = {ChecksumType::Sum, ChecksumType::Sum, ChecksumType::Sum};

    QPushButton *m_topMostBtn = nullptr;
    QLabel *m_informLabel = nullptr;

    QTimer *m_rxTimer = nullptr;
    QByteArray m_pendingRx;
    ChecksumDialog *m_checksumDialog = nullptr;
    ClockDialog *m_clockDialog = nullptr;

    bool m_loading = false;
    bool m_handlingSerialOpen = false;
    bool m_hexReceive = true;
    bool m_paused = false;
    bool m_saving = false;
    bool m_topMost = false;
    bool m_initialClosedUi = true;
    int m_receiveDelayMs = 25;

    int m_findPos = 0;
    int m_findColorIndex = 0;
    bool m_findHighlightValid = false;
    int m_findHighlightStart = 0;
    int m_findHighlightLen = 0;
    QColor m_findHighlightColor;

    quint64 m_recvFrames = 0;
    quint64 m_recvBytes = 0;
    quint64 m_sendFrames = 0;
    quint64 m_sendBytes = 0;
};
