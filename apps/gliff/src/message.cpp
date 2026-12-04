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

}  // namespace gliff
