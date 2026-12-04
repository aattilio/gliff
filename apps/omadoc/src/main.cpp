// Omadoc — read PDFs and fill AcroForm fields in an Omarchy-themed window.

#include <QGuiApplication>
#include <QFont>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QUrl>

#include "backend.h"
#include "portalfilepicker.h"
#include "pageprovider.h"
#include "theme.h"
#include "translator.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("omadoc"));
    app.setDesktopFileName(QStringLiteral("omadoc"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("omadoc")));
    app.setOrganizationName(QStringLiteral("Omacom"));
    app.setOrganizationDomain(QStringLiteral("omacom.io"));

    QQuickStyle::setStyle(QStringLiteral("Material"));
    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    theme.followSystemFont();
    const auto applyFont = [&app, &theme] {
        QFont font = app.font();
        font.setFamily(theme.fontFamily());
        app.setFont(font);
    };
    applyFont();
    QObject::connect(&theme, &Theme::fontChanged, &app, applyFont);
    auto *pages = new PageProvider();
    auto *filePicker = new PortalFilePicker(&app);
    Backend backend(pages, filePicker, &app);

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("pages"), pages);
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty(QStringLiteral("translator"), &translator);
    engine.rootContext()->setContextProperty(QStringLiteral("theme"), &theme);
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    const QStringList args = app.arguments();
    if (args.size() > 1 && !args.at(1).startsWith(QLatin1Char('-')))
        backend.openFile(QUrl::fromLocalFile(args.at(1)));

    return app.exec();
}
