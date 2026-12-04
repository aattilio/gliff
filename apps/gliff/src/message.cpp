#include "message.h"

#include "frame.h"

#include <QCborParserError>

#include <stdexcept>
#include <string>

namespace gliff {

QByteArray encodeProtocolMessage(const ProtocolMessage& message,
                                 MessageDirection direction) {
  if (!isKnownMessageVariant(direction, message.variant)) {
    throw std::invalid_argument("unknown protocol message variant");
  }
  QCborArray envelope;
  envelope.append(static_cast<qint64>(message.variant));
  envelope.append(message.fields);
  const QByteArray body = QCborValue(envelope).toCbor();
  if (body.size() > static_cast<qsizetype>(kMaxFrameBody)) {
    throw std::length_error("CBOR frame body exceeds the protocol limit");
  }
  return body;
}

std::optional<ProtocolMessage> decodeProtocolMessage(const QByteArray& body,
                                                     MessageDirection direction) {
  if (body.size() > static_cast<qsizetype>(kMaxFrameBody)) {
    throw std::length_error("CBOR frame body exceeds the protocol limit");
  }
  QCborParserError error;
  const auto decoded = QCborValue::fromCbor(body, &error);
  if (error.error != QCborError::NoError) {
    throw std::invalid_argument("invalid CBOR protocol message at byte " +
                                std::to_string(error.offset) + ": " +
                                error.errorString().toStdString());
  }
  if (!decoded.isArray()) {
    throw std::invalid_argument("protocol message envelope is not an array");
  }
  const auto envelope = decoded.toArray();
  if (envelope.size() != 2 || !envelope.at(0).isInteger() || !envelope.at(1).isArray()) {
    throw std::invalid_argument("protocol message envelope has the wrong shape");
  }
  const auto variant = envelope.at(0).toInteger(-1);
  if (variant < 0) {
    throw std::invalid_argument("protocol message variant is not a nonnegative integer");
  }
  const auto unsignedVariant = static_cast<quint64>(variant);
  if (!isKnownMessageVariant(direction, unsignedVariant)) {
    return std::nullopt;
  }
  return ProtocolMessage{unsignedVariant, envelope.at(1).toArray()};
}

bool isKnownMessageVariant(MessageDirection direction, quint64 variant) noexcept {
  if (direction == MessageDirection::Client) {
    return variant <= static_cast<quint64>(ClientMessageType::Pong);
  }
  return variant <= static_cast<quint64>(ServerMessageType::Ping);
}

void validateProtocolPayload(const ProtocolMessage& message,
                             MessageDirection direction,
                             quint32 payloadLength) {
  const auto fieldLength = [&message](qsizetype index) -> quint32 {
    if (message.fields.size() <= index || !message.fields.at(index).isInteger()) {
      throw std::invalid_argument("payload length field is missing or malformed");
    }
    const auto value = message.fields.at(index).toInteger(-1);
    if (value < 0 || static_cast<quint64>(value) > kMaxPayload) {
      throw std::length_error("individual payload exceeds the protocol limit");
    }
    return static_cast<quint32>(value);
  };

  quint64 declaredPayloadLength = 0;
  if (direction == MessageDirection::Client &&
      message.variant == static_cast<quint64>(ClientMessageType::ClipboardData)) {
    declaredPayloadLength = fieldLength(2);
  } else if (direction == MessageDirection::Server &&
             message.variant == static_cast<quint64>(ServerMessageType::VideoFrame)) {
    const auto mainLength = fieldLength(4);
    const auto auxiliaryLength = fieldLength(5);
    declaredPayloadLength = static_cast<quint64>(mainLength) + auxiliaryLength;
  } else if (direction == MessageDirection::Server &&
             message.variant == static_cast<quint64>(ServerMessageType::CursorShape)) {
    declaredPayloadLength = fieldLength(5);
  } else if (direction == MessageDirection::Server &&
             message.variant == static_cast<quint64>(ServerMessageType::ClipboardData)) {
    declaredPayloadLength = fieldLength(2);
  }

  if (declaredPayloadLength != payloadLength) {
    throw std::invalid_argument("frame payload length does not match its CBOR message");
  }
}

}  // namespace gliff
