#include "ui/CastV2Protocol.h"

#include <QtTest>

using memi::ui::castv2::Message;

class TestCastProtocol : public QObject {
    Q_OBJECT

  private slots:
    void testMessageRoundTrip() {
        const Message original{QStringLiteral("sender-0"), QStringLiteral("receiver-0"),
                               QStringLiteral("urn:x-cast:com.google.cast.tp.heartbeat"),
                               QByteArrayLiteral("{\"type\":\"PING\"}")};
        const std::optional<Message> decoded =
            memi::ui::castv2::decodeMessage(memi::ui::castv2::encodeMessage(original));

        QVERIFY(decoded.has_value());
        QCOMPARE(decoded->source, original.source);
        QCOMPARE(decoded->destination, original.destination);
        QCOMPARE(decoded->nameSpace, original.nameSpace);
        QCOMPARE(decoded->payload, original.payload);
    }

    void testBinaryMessageRoundTrip() {
        const Message original{QStringLiteral("receiver-0"), QStringLiteral("sender-0"),
                               QStringLiteral("urn:x-cast:com.google.cast.tp.deviceauth"),
                               QByteArray::fromHex("010203"), 1};
        const std::optional<Message> decoded =
            memi::ui::castv2::decodeMessage(memi::ui::castv2::encodeMessage(original));

        QVERIFY(decoded.has_value());
        QCOMPARE(decoded->payloadType, quint8{1});
        QCOMPARE(decoded->payload, original.payload);
    }

    void testRejectsMalformedMessages() {
        const QList<QByteArray> malformed{QByteArray::fromHex("12 80"),
                                          QByteArray::fromHex("12 05 61"),
                                          QByteArray::fromHex("0b"), QByteArray::fromHex("00")};

        for (const QByteArray& message : malformed) {
            QVERIFY(!memi::ui::castv2::decodeMessage(message).has_value());
        }
    }
};

QTEST_MAIN(TestCastProtocol)
#include "test_cast_protocol.moc"
