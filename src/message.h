#pragma once

#include <QCborArray>
#include <QCborValue>
#include <QByteArray>
#include <QMetaType>
#include <QStringList>
#include <QtGlobal>

#include <optional>

namespace gliff {

inline constexpr quint16 kProtocolVersion = 1;

enum class MessageDirection { Client, Server };

enum class Codec : quint64 { RawBgra = 0, H264 = 1, H265 = 2, Av1 = 3 };
enum class VideoPipeline : quint64 { Gpu = 0, Cpu = 1 };
enum class ChromaMode : quint64 { Native444 = 0, Dual420 = 1, Single420 = 2 };
enum class Axis : quint64 { Vertical = 0, Horizontal = 1 };

enum class ClientMessageType : quint64 {
  Hello = 0,
  Resize = 1,
  Key = 2,
  PointerMotion = 3,
  PointerButton = 4,
  PointerAxis = 5,
  FrameAck = 6,
  RequestKeyframe = 7,
  ClipboardOffer = 8,
  ClipboardRequest = 9,
  ClipboardData = 10,
  Ping = 11,
  Bye = 12,
  ClipboardAck = 13,
  ClipboardAbort = 14,
  Keymap = 15,
  Pong = 16,
};

enum class ServerMessageType : quint64 {
  HelloAck = 0,
  StreamConfig = 1,
  VideoFrame = 2,
  CursorShape = 3,
  CursorPos = 4,
  ClipboardOffer = 5,
  ClipboardRequest = 6,
  ClipboardData = 7,
  Pong = 8,
  Error = 9,
  ClipboardAck = 10,
  ClipboardAbort = 11,
  Ping = 12,
};

struct Rect {
  qint32 x = 0;
  qint32 y = 0;
  qint32 width = 0;
  qint32 height = 0;
};

struct ClientCaps {
  QList<Codec> codecs;
  quint32 maxWidth = 0;
  quint32 maxHeight = 0;
  QList<ChromaMode> chroma;
  QStringList features;
};

struct OutputInfo {
  QString name;
  quint32 width = 0;
  quint32 height = 0;
  quint32 scaleMilli = 0;
};

struct SessionInfo {
  bool headless = false;
  QString output;
};

struct ClientHello {
  quint16 version = kProtocolVersion;
  QString keymap;
  ClientCaps caps;
};

struct ServerHelloAck {
  quint16 version = kProtocolVersion;
  SessionInfo session;
  QList<OutputInfo> outputs;
  QStringList features;
};

// Minicbor's index-only enum representation is [variant, [field0, ...]].
// Keeping the field values as CBOR preserves nested arrays and byte strings;
// typed message constructors are added alongside the client/server port.
struct ProtocolMessage {
  quint64 variant = 0;
  QCborArray fields;
};

[[nodiscard]] ProtocolMessage makeClientHello(const ClientHello& hello);
[[nodiscard]] std::optional<ClientHello> parseClientHello(
    const ProtocolMessage& message);
[[nodiscard]] ProtocolMessage makeResizeMessage(quint32 width, quint32 height,
                                                float scale);
[[nodiscard]] ProtocolMessage makeKeyMessage(quint32 keycode, bool pressed);
[[nodiscard]] ProtocolMessage makePointerMotionMessage(double x, double y);
[[nodiscard]] ProtocolMessage makePointerButtonMessage(quint32 button,
                                                       bool pressed);
[[nodiscard]] ProtocolMessage makePointerAxisMessage(
    Axis axis, double value, std::optional<qint32> discrete, bool stop);
[[nodiscard]] ProtocolMessage makeFrameAckMessage(quint64 frameId,
                                                  quint64 decodedAtMs);
[[nodiscard]] ProtocolMessage makeRequestKeyframeMessage();
[[nodiscard]] ProtocolMessage makeClientPingMessage(quint64 timestamp);
[[nodiscard]] ProtocolMessage makeClientPongMessage(quint64 timestamp);
[[nodiscard]] ProtocolMessage makeServerPingMessage(quint64 timestamp);
[[nodiscard]] ProtocolMessage makeServerPongMessage(quint64 timestamp,
                                                    quint64 serverNowMs);
[[nodiscard]] ProtocolMessage makeByeMessage();
[[nodiscard]] ProtocolMessage makeKeymapMessage(const QString& keymap);
[[nodiscard]] std::optional<ServerHelloAck> parseServerHelloAck(
    const ProtocolMessage& message);
[[nodiscard]] ProtocolMessage makeServerHelloAck(
    const SessionInfo& session, const QList<OutputInfo>& outputs,
    const QStringList& features = {});

// A newer peer may send a message variant unknown to this build. Return
// std::nullopt for that message so the framed transport can skip its payload.
[[nodiscard]] QByteArray encodeProtocolMessage(const ProtocolMessage& message,
                                               MessageDirection direction);
[[nodiscard]] std::optional<ProtocolMessage> decodeProtocolMessage(
    const QByteArray& body, MessageDirection direction);
void validateProtocolPayload(const ProtocolMessage& message,
                             MessageDirection direction,
                             quint32 payloadLength);

[[nodiscard]] bool isKnownMessageVariant(MessageDirection direction,
                                         quint64 variant) noexcept;

}  // namespace gliff

Q_DECLARE_METATYPE(gliff::ProtocolMessage)
