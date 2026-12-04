#include "backend.h"

#include "pageprovider.h"
#include "filepicker.h"

#include <QFileInfo>
#include <QDir>
#include <QSaveFile>
#include <QUrl>

#include <poppler-form.h>
#include <poppler-qt6.h>

#include <algorithm>

Backend::Backend(PageProvider *pages, FilePicker *filePicker, QObject *parent)
    : QObject(parent), m_pageProvider(pages), m_filePicker(filePicker) {
    connect(m_filePicker, &FilePicker::openSelected, this, &Backend::openFile);
    connect(m_filePicker, &FilePicker::saveSelected, this, &Backend::saveCopy);
    connect(m_filePicker, &FilePicker::failed, this, &Backend::setNotice);
}

Backend::~Backend() = default;

QString Backend::fileName() const {
    return m_path.isEmpty() ? QString() : QFileInfo(m_path).fileName();
}

bool Backend::canSaveForms() const {
    return m_document && m_dirty && m_document->okToFillForm() &&
        m_document->formType() == Poppler::Document::AcroForm;
}

QUrl Backend::defaultSaveUrl() const {
    if (m_path.isEmpty())
        return {};
    const QFileInfo source(m_path);
    const QString name = source.completeBaseName() + QStringLiteral("-filled.pdf");
    return QUrl::fromLocalFile(source.absoluteDir().filePath(name));
}

void Backend::openPicker() {
    if (m_filePicker)
        m_filePicker->openPdf();
}

void Backend::savePicker() {
    if (canSaveForms() && m_filePicker)
        m_filePicker->savePdf(defaultSaveUrl());
}

qreal Backend::pageWidth(int index) const {
    return index >= 0 && index < pageCount() ? m_pageSizes[size_t(index)].width() : 0;
}

qreal Backend::pageHeight(int index) const {
    return index >= 0 && index < pageCount() ? m_pageSizes[size_t(index)].height() : 0;
}

QVariantList Backend::formFieldsForPage(int page) const {
    QVariantList result;
    for (size_t i = 0; i < m_forms.size(); ++i) {
        const auto &entry = m_forms[i];
        if (entry.page != page || !entry.field || !entry.field->isVisible())
            continue;

        const QRectF rect = entry.field->rect();
        QVariantMap item{
            {QStringLiteral("id"), int(i)},
            {QStringLiteral("name"), entry.field->uiName()},
            {QStringLiteral("x"), rect.x()},
            {QStringLiteral("y"), rect.y()},
            {QStringLiteral("width"), rect.width()},
            {QStringLiteral("height"), rect.height()},
            {QStringLiteral("readOnly"), entry.field->isReadOnly() || !m_document->okToFillForm()},
            {QStringLiteral("type"), QStringLiteral("signature")},
            {QStringLiteral("value"), QString()},
            {QStringLiteral("choices"), QStringList()},
            {QStringLiteral("choice"), -1},
        };

        if (auto *text = dynamic_cast<Poppler::FormFieldText *>(entry.field.get())) {
            item[QStringLiteral("type")] = QStringLiteral("text");
            item[QStringLiteral("value")] = text->text();
        } else if (auto *choice = dynamic_cast<Poppler::FormFieldChoice *>(entry.field.get())) {
            item[QStringLiteral("type")] = QStringLiteral("choice");
            item[QStringLiteral("choices")] = choice->choices();
            item[QStringLiteral("editable")] = choice->choiceType() == Poppler::FormFieldChoice::ComboBox && choice->isEditable();
            const QList<int> current = choice->currentChoices();
            item[QStringLiteral("choice")] = current.isEmpty() ? -1 : current.constFirst();
            if (choice->choiceType() == Poppler::FormFieldChoice::ComboBox && choice->isEditable())
                item[QStringLiteral("value")] = choice->editChoice();
        } else if (auto *button = dynamic_cast<Poppler::FormFieldButton *>(entry.field.get())) {
            item[QStringLiteral("type")] = button->buttonType() == Poppler::FormFieldButton::Push
                ? QStringLiteral("push")
                : button->buttonType() == Poppler::FormFieldButton::Radio
                    ? QStringLiteral("radio") : QStringLiteral("button");
            item[QStringLiteral("value")] = button->state();
            item[QStringLiteral("caption")] = button->caption();
        }
        result.append(item);
    }
    return result;
}

QVariant Backend::formFieldValue(int index) const {
    if (index < 0 || size_t(index) >= m_forms.size())
        return {};
    const Poppler::FormField *field = m_forms[size_t(index)].field.get();
    if (const auto *text = dynamic_cast<const Poppler::FormFieldText *>(field))
        return text->text();
    if (const auto *choice = dynamic_cast<const Poppler::FormFieldChoice *>(field)) {
        if (choice->choiceType() == Poppler::FormFieldChoice::ComboBox && choice->isEditable())
            return choice->editChoice();
        const QList<int> current = choice->currentChoices();
        return current.isEmpty() ? -1 : current.constFirst();
    }
    if (const auto *button = dynamic_cast<const Poppler::FormFieldButton *>(field))
        return button->state();
    return {};
}

bool Backend::openFile(const QUrl &url) {
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    if (!QFileInfo(path).isFile()) {
        setNotice(tr("Can't find %1.").arg(QFileInfo(path).fileName()));
        return false;
    }

    auto document = Poppler::Document::load(path);
    if (!document) {
        setNotice(tr("%1 isn't a PDF Omadoc can read.").arg(QFileInfo(path).fileName()));
        return false;
    }
    if (document->isLocked()) {
        setNotice(tr("%1 is password protected.").arg(QFileInfo(path).fileName()));
        return false;
    }
    if (document->numPages() <= 0) {
        setNotice(tr("%1 has no pages.").arg(QFileInfo(path).fileName()));
        return false;
    }

    document->setRenderHint(Poppler::Document::Antialiasing);
    document->setRenderHint(Poppler::Document::TextAntialiasing);
    std::vector<std::unique_ptr<Poppler::Page>> pages;
    std::vector<FormEntry> forms;
    std::vector<QSizeF> pageSizes;
    pages.reserve(size_t(document->numPages()));
    pageSizes.reserve(size_t(document->numPages()));
    for (int i = 0; i < document->numPages(); ++i) {
        auto page = document->page(i);
        if (!page) {
            setNotice(tr("Can't read page %1.").arg(i + 1));
            return false;
        }
        pageSizes.push_back(page->pageSizeF());
        auto fields = page->formFields();
        for (auto &field : fields)
            forms.push_back({i, std::move(field)});
        pages.push_back(std::move(page));
    }

    resetDocument();
    m_document = std::move(document);
    m_path = QFileInfo(path).absoluteFilePath();
    m_pageSizes = std::move(pageSizes);
    m_pages = std::move(pages);
    m_forms = std::move(forms);

    ++m_generation;
    m_currentPage = 0;
    if (m_pageProvider)
        m_pageProvider->setDocument(m_path, m_generation);
    m_dirty = false;
    setNotice({});
    emit documentChanged();
    emit currentPageChanged();
    emit dirtyChanged();
    emit formsChanged();
    return true;
}

void Backend::setCurrentPage(int page) {
    if (page < 0 || page >= pageCount() || m_currentPage == page)
        return;
    m_currentPage = page;
    emit currentPageChanged();
}

bool Backend::search(const QString &text) {
    if (text.trimmed().isEmpty() || m_pages.empty())
        return false;
    for (int offset = 0; offset < pageCount(); ++offset) {
        const int pageIndex = (m_currentPage + offset) % pageCount();
        const QList<QRectF> matches = m_pages[size_t(pageIndex)]->search(
            text, Poppler::Page::IgnoreCase);
        if (!matches.isEmpty()) {
            setCurrentPage(pageIndex);
            setNotice({});
            return true;
        }
    }
    setNotice(tr("No match for “%1”.").arg(text));
    return false;
}

void Backend::setFormText(int index, const QString &value) {
    Poppler::FormField *field = nullptr;
    if (!formField(index, &field))
        return;
    auto *text = dynamic_cast<Poppler::FormFieldText *>(field);
    if (!text || text->isReadOnly() || !m_document->okToFillForm() || text->text() == value)
        return;
    text->setText(value);
    markFormChanged();
}

void Backend::setFormChoice(int index, int choiceIndex) {
    Poppler::FormField *field = nullptr;
    if (!formField(index, &field))
        return;
    auto *choice = dynamic_cast<Poppler::FormFieldChoice *>(field);
    if (!choice || choice->isReadOnly() || !m_document->okToFillForm())
        return;
    const QList<int> current = choice->currentChoices();
    if (current.size() == 1 && current.constFirst() == choiceIndex)
        return;
    choice->setCurrentChoices(choiceIndex < 0 ? QList<int>{} : QList<int>{choiceIndex});
    markFormChanged(true);
}

void Backend::setFormChoiceText(int index, const QString &value) {
    Poppler::FormField *field = nullptr;
    if (!formField(index, &field))
        return;
    auto *choice = dynamic_cast<Poppler::FormFieldChoice *>(field);
    if (!choice || choice->isReadOnly() || !choice->isEditable() || !m_document->okToFillForm() || choice->editChoice() == value)
        return;
    choice->setEditChoice(value);
    markFormChanged(true);
}

void Backend::setFormButton(int index, bool value) {
    Poppler::FormField *field = nullptr;
    if (!formField(index, &field))
        return;
    auto *button = dynamic_cast<Poppler::FormFieldButton *>(field);
    if (!button || button->isReadOnly() || !m_document->okToFillForm() || button->state() == value)
        return;
    button->setState(value);
    markFormChanged(true);
}

bool Backend::saveCopy(const QUrl &url) {
    if (!canSaveForms() || !url.isLocalFile())
        return false;
    const QString target = QFileInfo(url.toLocalFile()).absoluteFilePath();
    if (target == m_path) {
        setNotice(tr("Save a filled copy under a new name. The original stays unchanged."));
        return false;
    }

    QSaveFile output(target);
    output.setDirectWriteFallback(false);
    if (!output.open(QIODevice::WriteOnly)) {
        setNotice(tr("Can't save the PDF: %1").arg(output.errorString()));
        return false;
    }
    auto converter = m_document->pdfConverter();
    if (!converter) {
        output.cancelWriting();
        setNotice(tr("Can't save this PDF with its changes."));
        return false;
    }
    converter->setOutputDevice(&output);
    converter->setPDFOptions(Poppler::PDFConverter::WithChanges);
    if (!converter->convert() || !output.commit()) {
        output.cancelWriting();
        setNotice(tr("Can't save the PDF: %1").arg(output.errorString()));
        return false;
    }
    m_dirty = false;
    emit dirtyChanged();
    setNotice(tr("Filled copy saved."));
    return true;
}

void Backend::clearNotice() {
    setNotice({});
}

bool Backend::formField(int index, Poppler::FormField **field) {
    if (!m_document || !m_document->okToFillForm() || index < 0 || size_t(index) >= m_forms.size())
        return false;
    *field = m_forms[size_t(index)].field.get();
    return *field != nullptr;
}

void Backend::setNotice(const QString &notice) {
    if (m_notice == notice)
        return;
    m_notice = notice;
    emit noticeChanged();
}

void Backend::markFormChanged(bool refreshFormValues) {
    m_dirty = true;
    emit dirtyChanged();
    if (refreshFormValues) {
        ++m_formsRevision;
        emit formsChanged();
    }
}

void Backend::resetDocument() {
    m_forms.clear();
    m_pages.clear();
    m_pageSizes.clear();
    m_document.reset();
    m_path.clear();
    m_currentPage = 0;
    m_dirty = false;
}
