#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

namespace memi::ui::castv2 {

struct Message {
    QString source;
    QString destination;
    QString nameSpace;
    QByteArray payload;
    quint8 payloadType = 0;
};

inline void appendVarint(QByteArray& output, quint64 value) {
    while (value >= 0x80) {
        output.append(static_cast<char>((value & 0x7f) | 0x80));
        value >>= 7;
    }
    output.append(static_cast<char>(value));
}

inline bool readVarint(const QByteArray& input, qsizetype& offset, quint64& value) {
    value = 0;
    for (unsigned int shift = 0; shift < 64 && offset < input.size(); shift += 7) {
        const auto byte = static_cast<quint8>(input.at(offset++));
        if (shift == 63 && (byte & 0x7e) != 0) {
            return false;
        }
        value |= static_cast<quint64>(byte & 0x7f) << shift;
        if ((byte & 0x80) == 0) {
            return true;
        }
    }
    return false;
}

inline void appendStringField(QByteArray& output, quint32 field, const QString& value) {
    const QByteArray bytes = value.toUtf8();
    appendVarint(output, (static_cast<quint64>(field) << 3) | 2);
    appendVarint(output, static_cast<quint64>(bytes.size()));
    output.append(bytes);
}

inline void appendBytesField(QByteArray& output, quint32 field, const QByteArray& value) {
    appendVarint(output, (static_cast<quint64>(field) << 3) | 2);
    appendVarint(output, static_cast<quint64>(value.size()));
    output.append(value);
}

[[nodiscard]] inline QByteArray encodeMessage(const Message& message) {
    QByteArray output;
    appendVarint(output, 8);
    appendVarint(output, 0);
    appendStringField(output, 2, message.source);
    appendStringField(output, 3, message.destination);
    appendStringField(output, 4, message.nameSpace);
    appendVarint(output, 40);
    appendVarint(output, message.payloadType);
    if (message.payloadType == 0) {
        appendBytesField(output, 6, message.payload);
    } else {
        appendBytesField(output, 7, message.payload);
    }
    return output;
}

[[nodiscard]] inline std::optional<Message> decodeMessage(const QByteArray& input) {
    Message message;
    qsizetype offset = 0;
    bool hasProtocolVersion = false;
    bool hasPayloadType = false;
    bool hasStringPayload = false;
    bool hasBinaryPayload = false;
    QByteArray stringPayload;
    QByteArray binaryPayload;
    while (offset < input.size()) {
        quint64 key = 0;
        if (!readVarint(input, offset, key) || key == 0) {
            return std::nullopt;
        }
        const quint32 field = static_cast<quint32>(key >> 3);
        const quint32 wireType = static_cast<quint32>(key & 0x07);
        if (field == 0) {
            return std::nullopt;
        }
        if (wireType == 0) {
            quint64 value = 0;
            if (!readVarint(input, offset, value)) {
                return std::nullopt;
            }
            if (field == 1) {
                if (value != 0) {
                    return std::nullopt;
                }
                hasProtocolVersion = true;
            } else if (field == 5) {
                if (value > 1) {
                    return std::nullopt;
                }
                message.payloadType = static_cast<quint8>(value);
                hasPayloadType = true;
            }
        } else if (wireType == 1) {
            if (input.size() - offset < 8) {
                return std::nullopt;
            }
            offset += 8;
        } else if (wireType == 2) {
            quint64 length = 0;
            if (!readVarint(input, offset, length) ||
                length > static_cast<quint64>(input.size() - offset)) {
                return std::nullopt;
            }
            const QByteArray value = input.mid(offset, static_cast<qsizetype>(length));
            if (field == 2) {
                message.source = QString::fromUtf8(value);
            } else if (field == 3) {
                message.destination = QString::fromUtf8(value);
            } else if (field == 4) {
                message.nameSpace = QString::fromUtf8(value);
            } else if (field == 6 || field == 7) {
                if (field == 6) {
                    stringPayload = value;
                    hasStringPayload = true;
                } else {
                    binaryPayload = value;
                    hasBinaryPayload = true;
                }
            }
            offset += static_cast<qsizetype>(length);
        } else if (wireType == 5) {
            if (input.size() - offset < 4) {
                return std::nullopt;
            }
            offset += 4;
        } else {
            return std::nullopt;
        }
    }
    if (!hasProtocolVersion || !hasPayloadType || message.source.isEmpty() ||
        message.destination.isEmpty() || message.nameSpace.isEmpty() ||
        (message.payloadType == 0 && !hasStringPayload) ||
        (message.payloadType == 1 && !hasBinaryPayload)) {
        return std::nullopt;
    }
    message.payload = message.payloadType == 0 ? stringPayload : binaryPayload;
    return message;
}

} // namespace memi::ui::castv2
