#pragma once

#include <QObject>
#include <QRectF>
#include <QSizeF>
#include <QString>
#include <QUrl>
#include <QVariant>
#include <QVariantList>

#include <memory>
#include <vector>

namespace Poppler {
class Document;
class FormField;
class Page;
}

class PageProvider;
class FilePicker;

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool hasDocument READ hasDocument NOTIFY documentChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY documentChanged)
    Q_PROPERTY(int pageCount READ pageCount NOTIFY documentChanged)
    Q_PROPERTY(int currentPage READ currentPage NOTIFY currentPageChanged)
    Q_PROPERTY(int generation READ generation NOTIFY documentChanged)
    Q_PROPERTY(bool dirty READ dirty NOTIFY dirtyChanged)
    Q_PROPERTY(bool canSaveForms READ canSaveForms NOTIFY dirtyChanged)
    Q_PROPERTY(QUrl defaultSaveUrl READ defaultSaveUrl NOTIFY documentChanged)
    Q_PROPERTY(int formsRevision READ formsRevision NOTIFY formsChanged)
    Q_PROPERTY(QString notice READ notice NOTIFY noticeChanged)

public:
    explicit Backend(PageProvider *pages, FilePicker *filePicker, QObject *parent = nullptr);
    ~Backend() override;

    bool hasDocument() const { return bool(m_document); }
    QString fileName() const;
    int pageCount() const { return int(m_pageSizes.size()); }
    int currentPage() const { return m_currentPage; }
    int generation() const { return m_generation; }
    bool dirty() const { return m_dirty; }
    bool canSaveForms() const;
    QUrl defaultSaveUrl() const;
    int formsRevision() const { return m_formsRevision; }
    QString notice() const { return m_notice; }

    Q_INVOKABLE qreal pageWidth(int index) const;
    Q_INVOKABLE qreal pageHeight(int index) const;
    Q_INVOKABLE QVariantList formFieldsForPage(int page) const;
    Q_INVOKABLE QVariant formFieldValue(int index) const;
    Q_INVOKABLE void openPicker();
    Q_INVOKABLE void savePicker();

public slots:
    bool openFile(const QUrl &url);
    void setCurrentPage(int page);
    bool search(const QString &text);
    void setFormText(int field, const QString &value);
    void setFormChoice(int field, int choice);
    void setFormChoiceText(int field, const QString &value);
    void setFormButton(int field, bool value);
    bool saveCopy(const QUrl &url);
    void clearNotice();

signals:
    void documentChanged();
    void currentPageChanged();
    void dirtyChanged();
    void formsChanged();
    void noticeChanged();

private:
    struct FormEntry {
        int page = -1;
        std::unique_ptr<Poppler::FormField> field;
    };

    bool formField(int index, Poppler::FormField **field);
    void setNotice(const QString &notice);
    void markFormChanged(bool refreshFormValues = false);
    void resetDocument();

    PageProvider *m_pageProvider = nullptr;
    FilePicker *m_filePicker = nullptr;
    std::unique_ptr<Poppler::Document> m_document;
    std::vector<std::unique_ptr<Poppler::Page>> m_pages;
    std::vector<FormEntry> m_forms;
    std::vector<QSizeF> m_pageSizes;
    QString m_path;
    QString m_notice;
    int m_currentPage = 0;
    int m_generation = 0;
    int m_formsRevision = 0;
    bool m_dirty = false;
};
