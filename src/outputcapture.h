#pragma once

#include <QByteArray>
#include <QString>
#include <QtGlobal>

namespace gliff {

struct CapturedOutputFrame {
  quint32 width = 0;
  quint32 height = 0;
  quint32 stride = 0;
  quint32 transform = 0;
  quint64 presentationTimeNs = 0;
  QByteArray pixels;
};

// Captures one output using ext-image-copy-capture and wl_shm. Call from a
// worker thread: the compositor round trips are synchronous by design.
class OutputCapture final {
 public:
  [[nodiscard]] static CapturedOutputFrame capture(const QString& outputName);
};

}  // namespace gliff
