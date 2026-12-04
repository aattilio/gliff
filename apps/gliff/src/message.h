#pragma once

#include <QCborArray>
#include <QCborValue>
#include <QByteArray>
#include <QtGlobal>

#include <optional>

namespace gliff {

inline constexpr quint16 kProtocolVersion = 1;

enum class MessageDirection { Client, Server };

// Minicbor's index-only enum representation is [variant, [field0, ...]].
// Keeping the field values as CBOR preserves nested arrays and byte strings;
// typed message constructors are added alongside the client/server port.
struct ProtocolMessage {
  quint64 variant = 0;
  QCborArray fields;
};

// A newer peer may send a message variant unknown to this build. Return
// std::nullopt for that message so the framed transport can skip its payload.
[[nodiscard]] QByteArray encodeProtocolMessage(const ProtocolMessage& message,
                                               MessageDirection direction);
[[nodiscard]] std::optional<ProtocolMessage> decodeProtocolMessage(
    const QByteArray& body, MessageDirection direction);

[[nodiscard]] bool isKnownMessageVariant(MessageDirection direction,
                                         quint64 variant) noexcept;

}  // namespace gliff
