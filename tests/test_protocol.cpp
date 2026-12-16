#include <QtTest>
#include <QByteArray>
#include <QString>

#include "protocol.h"

class TestProtocol : public QObject
{
    Q_OBJECT
private slots:
    void crcStandardVectors()
    {
        QCOMPARE(static_cast<int>(crc8(QByteArray("123456789"))), 0xF4);
        QCOMPARE(static_cast<int>(crc16Modbus(QByteArray("123456789"))), 0x4B37);
        QCOMPARE(crc32(QByteArray("123456789")), 0xCBF43926u);
        QCOMPARE(static_cast<int>(sum16(QByteArray::fromHex("010203"))), 6);
    }

    void checksumFormats()
    {
        const QByteArray data = QByteArray::fromHex("010203");
        QCOMPARE(checksumHexString(ChecksumType::Sum, ChecksumOrder::LowByteOnly, data), QStringLiteral(" 06"));
        QCOMPARE(checksumHexString(ChecksumType::Sum, ChecksumOrder::LowHigh, data), QStringLiteral(" 06 00"));
        QCOMPARE(checksumHexString(ChecksumType::Sum, ChecksumOrder::HighLow, data), QStringLiteral(" 00 06"));

        const QByteArray modbus = QByteArray::fromHex("010300000001");
        QCOMPARE(checksumHexString(ChecksumType::Crc16Modbus, ChecksumOrder::LowHigh, modbus),
                 QStringLiteral(" 84 0A"));
        QCOMPARE(checksumHexString(ChecksumType::Crc16Modbus, ChecksumOrder::HighLow, modbus),
                 QStringLiteral(" 0A 84"));
        QCOMPARE(checksumHexString(ChecksumType::Crc16Modbus, ChecksumOrder::LowByteOnly, modbus),
                 QStringLiteral(" 84"));

        const QByteArray crcData = QByteArray::fromHex("01020304");
        QCOMPARE(checksumHexString(ChecksumType::Crc32, ChecksumOrder::LowHigh, crcData),
                 QStringLiteral(" CD FB 3C B6"));
        QCOMPARE(checksumHexString(ChecksumType::Crc32, ChecksumOrder::HighLow, crcData),
                 QStringLiteral(" B6 3C FB CD"));
        QCOMPARE(checksumHexString(ChecksumType::Crc32, ChecksumOrder::LowByteOnly, crcData),
                 QStringLiteral(" CD"));

        QCOMPARE(checksumByteLength(ChecksumType::Sum, ChecksumOrder::LowByteOnly), 1);
        QCOMPARE(checksumByteLength(ChecksumType::Sum, ChecksumOrder::HighLow), 2);
        QCOMPARE(checksumByteLength(ChecksumType::Crc8, ChecksumOrder::HighLow), 1);
        QCOMPARE(checksumByteLength(ChecksumType::Crc16Modbus, ChecksumOrder::LowHigh), 2);
        QCOMPARE(checksumByteLength(ChecksumType::Crc32, ChecksumOrder::LowHigh), 4);
        QCOMPARE(checksumByteLength(ChecksumType::Crc32, ChecksumOrder::LowByteOnly), 1);
    }

    void hexParsing()
    {
        QByteArray out;
        QVERIFY(parseHexBytes(QStringLiteral("AA 01 02"), out));
        QCOMPARE(out, QByteArray::fromHex("AA0102"));

        QVERIFY(parseHexBytes(QStringLiteral("AA0102"), out));
        QCOMPARE(out, QByteArray::fromHex("AA0102"));

        QVERIFY(parseHexBytes(QStringLiteral("0xAA, 0x01; 2"), out));
        QCOMPARE(out, QByteArray::fromHex("AA0102"));

        QVERIFY(parseHexBytes(QStringLiteral("   "), out));
        QVERIFY(out.isEmpty());

        QString error;
        QVERIFY(!parseHexBytes(QStringLiteral("GG"), out, &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!parseHexBytes(QStringLiteral("ABC"), out, &error));
        QVERIFY(!parseHexBytes(QStringLiteral("AA ZZ"), out, &error));
    }

    void hexFormatting()
    {
        QCOMPARE(formatHex(QByteArray::fromHex("00ABFF")), QStringLiteral("00 AB FF"));
        QCOMPARE(formatHex(QByteArray::fromHex("00ABFF"), true), QStringLiteral("00 AB FF "));
        QCOMPARE(formatHex(QByteArray()), QString());
    }

    void autoIncrement()
    {
        bool ok = false;
        QString error;

        QByteArray result = incrementBytes(QByteArray::fromHex("01020304"), 2, 2, 1, &ok, &error);
        QVERIFY2(ok, qPrintable(error));
        QCOMPARE(result, QByteArray::fromHex("01030304"));

        result = incrementBytes(QByteArray::fromHex("FFFFAA"), 1, 2, 1, &ok, &error);
        QVERIFY2(ok, qPrintable(error));
        QCOMPARE(result, QByteArray::fromHex("0000AA"));

        result = incrementBytes(QByteArray::fromHex("010203"), 2, 1, 5, &ok, &error);
        QVERIFY2(ok, qPrintable(error));
        QCOMPARE(result, QByteArray::fromHex("010703"));

        result = incrementBytes(QByteArray::fromHex("010203"), 1, 1, -1, &ok, &error);
        QVERIFY2(ok, qPrintable(error));
        QCOMPARE(result, QByteArray::fromHex("000203"));

        result = incrementBytes(QByteArray::fromHex("01020304"), 4, 1, 1, &ok, &error);
        QVERIFY2(ok, qPrintable(error));
        QCOMPARE(result, QByteArray::fromHex("01020305"));

        incrementBytes(QByteArray::fromHex("01"), 1, 2, 1, &ok, &error);
        QVERIFY(!ok);
        QVERIFY(!error.isEmpty());

        incrementBytes(QByteArray::fromHex("0102"), 3, 1, 1, &ok, &error);
        QVERIFY(!ok);
    }

    void gbkCodec()
    {
        const QString text = QString::fromUtf8("中文测试ABC123");
        const QByteArray encoded = encodeGb2312(text);
        QVERIFY(!encoded.isEmpty());
        QCOMPARE(decodeGb2312(encoded), text);
    }
};

QTEST_GUILESS_MAIN(TestProtocol)

#include "test_protocol.moc"
