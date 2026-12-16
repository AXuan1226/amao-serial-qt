#pragma once

#include <QByteArray>
#include <QString>
#include <QtGlobal>

enum class ChecksumType {
    Sum = 0,
    Crc8 = 1,
    Crc16Modbus = 2,
    Crc32 = 3,
};

enum class ChecksumOrder {
    LowByteOnly = 0,
    LowHigh = 1,
    HighLow = 2,
};

QString checksumTypeName(ChecksumType type);
QString checksumOrderName(ChecksumOrder order);

quint8 crc8(const QByteArray &data);
quint16 crc16Modbus(const QByteArray &data);
quint32 crc32(const QByteArray &data);
quint16 sum16(const QByteArray &data);

int checksumByteLength(ChecksumType type, ChecksumOrder order);
QByteArray checksumBytes(ChecksumType type, ChecksumOrder order, const QByteArray &data);
QString checksumHexString(ChecksumType type, ChecksumOrder order, const QByteArray &data);

/// Parses user-entered hex text. Accepts "AA 01 02", "AA0102", "0xAA,0x01"
/// and mixed whitespace/comma separators, as well as single-digit tokens.
bool parseHexBytes(const QString &text, QByteArray &out, QString *error = nullptr);
QString formatHex(const QByteArray &data, bool trailingSpace = false);

/// Reproduces the V2.0 "step auto increment" feature on a byte array.
/// The window [startByteOneBased, startByteOneBased + cycleBytes - 1] is
/// treated as a little-endian unsigned integer and incremented by step.
QByteArray incrementBytes(QByteArray data, int startByteOneBased, int cycleBytes,
                          qint64 step, bool *ok = nullptr, QString *error = nullptr);

QString decodeGb2312(const QByteArray &bytes);
QByteArray encodeGb2312(const QString &text);
