#include "protocol.h"

#include <QRegularExpression>
#include <QStringList>
#include <QTextCodec>
#include <QVector>

#include <algorithm>

namespace {

const quint8 *crc8Table()
{
    static const auto table = [] {
        QByteArray t(256, '\0');
        for (int i = 0; i < 256; ++i) {
            quint8 crc = static_cast<quint8>(i);
            for (int bit = 0; bit < 8; ++bit)
                crc = (crc & 0x80) ? static_cast<quint8>((crc << 1) ^ 0x07)
                                   : static_cast<quint8>(crc << 1);
            t[i] = static_cast<char>(crc);
        }
        return t;
    }();
    return reinterpret_cast<const quint8 *>(table.constData());
}

const quint16 *crc16Table()
{
    static const auto table = [] {
        QVector<quint16> t(256);
        for (int i = 0; i < 256; ++i) {
            quint16 crc = static_cast<quint16>(i);
            for (int bit = 0; bit < 8; ++bit)
                crc = (crc & 1) ? static_cast<quint16>((crc >> 1) ^ 0xA001)
                                : static_cast<quint16>(crc >> 1);
            t[i] = crc;
        }
        return t;
    }();
    return table.constData();
}

const quint32 *crc32Table()
{
    static const auto table = [] {
        QVector<quint32> t(256);
        for (quint32 i = 0; i < 256; ++i) {
            quint32 crc = i;
            for (int bit = 0; bit < 8; ++bit)
                crc = (crc & 1) ? ((crc >> 1) ^ 0xEDB88320u) : (crc >> 1);
            t[i] = crc;
        }
        return t;
    }();
    return table.constData();
}

bool isHexDigit(QChar ch, int &value)
{
    const ushort u = ch.unicode();
    if (u >= '0' && u <= '9') { value = u - '0'; return true; }
    if (u >= 'a' && u <= 'f') { value = u - 'a' + 10; return true; }
    if (u >= 'A' && u <= 'F') { value = u - 'A' + 10; return true; }
    return false;
}

} // namespace

QString checksumTypeName(ChecksumType type)
{
    switch (type) {
    case ChecksumType::Sum: return QStringLiteral("Sum 和校验");
    case ChecksumType::Crc8: return QStringLiteral("CRC8");
    case ChecksumType::Crc16Modbus: return QStringLiteral("CRC16 (ModBus)");
    case ChecksumType::Crc32: return QStringLiteral("CRC32");
    }
    return QString();
}

QString checksumOrderName(ChecksumOrder order)
{
    switch (order) {
    case ChecksumOrder::LowByteOnly: return QStringLiteral("仅低字节");
    case ChecksumOrder::LowHigh: return QStringLiteral("低高（低字节在前）");
    case ChecksumOrder::HighLow: return QStringLiteral("高低（高字节在前）");
    }
    return QString();
}

quint8 crc8(const QByteArray &data)
{
    const quint8 *table = crc8Table();
    quint8 crc = 0;
    for (char raw : data)
        crc = table[static_cast<quint8>(crc ^ static_cast<quint8>(raw))];
    return crc;
}

quint16 crc16Modbus(const QByteArray &data)
{
    const quint16 *table = crc16Table();
    quint16 crc = 0xFFFF;
    for (char raw : data)
        crc = static_cast<quint16>((crc >> 8) ^ table[(crc ^ static_cast<quint8>(raw)) & 0xFF]);
    return crc;
}

quint32 crc32(const QByteArray &data)
{
    const quint32 *table = crc32Table();
    quint32 crc = 0xFFFFFFFFu;
    for (char raw : data)
        crc = (crc >> 8) ^ table[(crc ^ static_cast<quint8>(raw)) & 0xFF];
    return crc ^ 0xFFFFFFFFu;
}

quint16 sum16(const QByteArray &data)
{
    quint32 sum = 0;
    for (char raw : data)
        sum += static_cast<quint8>(raw);
    return static_cast<quint16>(sum & 0xFFFF);
}

int checksumByteLength(ChecksumType type, ChecksumOrder order)
{
    switch (type) {
    case ChecksumType::Sum:
    case ChecksumType::Crc16Modbus:
        return order == ChecksumOrder::LowByteOnly ? 1 : 2;
    case ChecksumType::Crc8:
        return 1;
    case ChecksumType::Crc32:
        return order == ChecksumOrder::LowByteOnly ? 1
             : order == ChecksumOrder::LowHigh ? 4 : 4;
    }
    return 1;
}

QByteArray checksumBytes(ChecksumType type, ChecksumOrder order, const QByteArray &data)
{
    QByteArray result;
    auto appendWord = [&](quint16 value, bool is32) {
        const quint8 b0 = static_cast<quint8>(value & 0xFF);
        const quint8 b1 = static_cast<quint8>((value >> 8) & 0xFF);
        Q_UNUSED(is32);
        if (order == ChecksumOrder::HighLow) {
            result.append(static_cast<char>(b1));
            result.append(static_cast<char>(b0));
        } else {
            result.append(static_cast<char>(b0));
            if (order == ChecksumOrder::LowHigh)
                result.append(static_cast<char>(b1));
        }
    };

    switch (type) {
    case ChecksumType::Sum:
        appendWord(sum16(data), false);
        break;
    case ChecksumType::Crc8:
        result.append(static_cast<char>(crc8(data)));
        break;
    case ChecksumType::Crc16Modbus:
        appendWord(crc16Modbus(data), false);
        break;
    case ChecksumType::Crc32: {
        const quint32 value = crc32(data);
        if (order == ChecksumOrder::HighLow) {
            result.append(static_cast<char>((value >> 24) & 0xFF));
            result.append(static_cast<char>((value >> 16) & 0xFF));
            result.append(static_cast<char>((value >> 8) & 0xFF));
            result.append(static_cast<char>(value & 0xFF));
        } else {
            result.append(static_cast<char>(value & 0xFF));
            if (order == ChecksumOrder::LowHigh) {
                result.append(static_cast<char>((value >> 8) & 0xFF));
                result.append(static_cast<char>((value >> 16) & 0xFF));
                result.append(static_cast<char>((value >> 24) & 0xFF));
            }
        }
        break;
    }
    }
    return result;
}

QString checksumHexString(ChecksumType type, ChecksumOrder order, const QByteArray &data)
{
    const QByteArray bytes = checksumBytes(type, order, data);
    QString out;
    for (char raw : bytes)
        out += QLatin1Char(' ') + QString::number(static_cast<quint8>(raw), 16).rightJustified(2, QLatin1Char('0')).toUpper();
    return out;
}

bool parseHexBytes(const QString &text, QByteArray &out, QString *error)
{
    out.clear();
    QString normalized = text.trimmed();
    if (normalized.isEmpty())
        return true;
    normalized.replace(',', ' ');
    normalized.replace(';', ' ');
    normalized.replace('\t', ' ');
    normalized.replace('\r', ' ');
    normalized.replace('\n', ' ');
    const QStringList tokens = normalized.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);

    for (QString token : tokens) {
        if (token.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive) ||
            token.startsWith(QStringLiteral("0X"), Qt::CaseInsensitive))
            token = token.mid(2);
        if (token.isEmpty()) {
            if (error)
                *error = QStringLiteral("空的十六进制数据");
            return false;
        }

        auto parsePair = [&](const QString &pair) -> bool {
            if (pair.size() == 1) {
                int v = 0;
                if (!isHexDigit(pair.at(0), v)) {
                    if (error)
                        *error = QStringLiteral("'%1' 不是有效的十六进制数").arg(pair);
                    return false;
                }
                out.append(static_cast<char>(v));
                return true;
            }
            int hi = 0, lo = 0;
            if (!isHexDigit(pair.at(0), hi) || !isHexDigit(pair.at(1), lo)) {
                if (error)
                    *error = QStringLiteral("'%1' 不是有效的十六进制数").arg(pair);
                return false;
            }
            out.append(static_cast<char>((hi << 4) | lo));
            return true;
        };

        if (token.size() <= 2) {
            if (!parsePair(token))
                return false;
        } else {
            if (token.size() % 2 != 0) {
                if (error)
                    *error = QStringLiteral("十六进制数据位数必须为偶数：'%1'").arg(token);
                return false;
            }
            for (int i = 0; i < token.size(); i += 2) {
                if (!parsePair(token.mid(i, 2)))
                    return false;
            }
        }
    }
    return true;
}

QString formatHex(const QByteArray &data, bool trailingSpace)
{
    QString out;
    for (int i = 0; i < data.size(); ++i) {
        if (i)
            out += QLatin1Char(' ');
        out += QString::number(static_cast<quint8>(data.at(i)), 16)
                   .rightJustified(2, QLatin1Char('0')).toUpper();
    }
    if (trailingSpace && !out.isEmpty())
        out += QLatin1Char(' ');
    return out;
}

QByteArray incrementBytes(QByteArray data, int startByteOneBased, int cycleBytes,
                          qint64 step, bool *ok, QString *error)
{
    if (ok)
        *ok = true;
    const int start = startByteOneBased - 1;
    const int cycle = qBound(1, cycleBytes, 4);
    if (start < 0 || start >= data.size()) {
        if (ok)
            *ok = false;
        if (error)
            *error = QStringLiteral("起始字节超出数据长度");
        return data;
    }
    if (start + cycle > data.size()) {
        if (ok)
            *ok = false;
        if (error)
            *error = QStringLiteral("起始字节 + 自增周期超出数据长度");
        return data;
    }

    quint64 value = 0;
    for (int i = 0; i < cycle; ++i)
        value |= (static_cast<quint64>(static_cast<quint8>(data.at(start + i))) << (8 * i));
    const quint64 mask = (cycle == 8) ? ~quint64(0) : ((quint64(1) << (8 * cycle)) - 1);
    value = (value + static_cast<quint64>(step)) & mask;
    for (int i = 0; i < cycle; ++i)
        data[start + i] = static_cast<char>((value >> (8 * i)) & 0xFF);
    return data;
}

QString decodeGb2312(const QByteArray &bytes)
{
    if (QTextCodec *codec = QTextCodec::codecForName("GBK"))
        return codec->toUnicode(bytes);
    if (QTextCodec *codec = QTextCodec::codecForName("GB18030"))
        return codec->toUnicode(bytes);
    return QString::fromLocal8Bit(bytes);
}

QByteArray encodeGb2312(const QString &text)
{
    if (QTextCodec *codec = QTextCodec::codecForName("GBK"))
        return codec->fromUnicode(text);
    if (QTextCodec *codec = QTextCodec::codecForName("GB18030"))
        return codec->fromUnicode(text);
    return text.toLocal8Bit();
}
