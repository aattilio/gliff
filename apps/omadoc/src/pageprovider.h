#pragma once

#include <QMutex>
#include <QQuickAsyncImageProvider>
#include <QThreadPool>

#include <memory>

struct RenderSource {
    QMutex mutex;
    QString path;
    int generation = 0;
};

class PageProvider : public QQuickAsyncImageProvider {
public:
    PageProvider();
    ~PageProvider() override;

    void setDocument(const QString &path, int generation);
    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &requestedSize) override;

private:
    std::shared_ptr<RenderSource> m_source;
    QThreadPool m_pool;
};
