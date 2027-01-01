#include "app.h"
#include "folder.h"
#include "haze.h"
#include "places.h"
#include "server.h"
#include "style.h"
#include "update.h"
#include "work.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QLoggingCategory>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <cstdio>
#include <cstring>

int main(int argc, char **argv)
{
    QApplication::setApplicationName(QStringLiteral("tuxfiles"));
    QApplication::setApplicationDisplayName(QStringLiteral("TuxFiles"));
    QApplication::setApplicationVersion(QStringLiteral(VERSION));
    QApplication::setDesktopFileName(QStringLiteral("io.github.ramosbiro.TuxFiles"));
    for (int i = 1; i < argc; i++)
        if (!std::strcmp(argv[i], "--version") || !std::strcmp(argv[i], "-v"))  // without a screen too: the update asks it
            return std::printf("TuxFiles %s\n", VERSION) < 0;
    if (qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY") && qEnvironmentVariableIsEmpty("DISPLAY") && qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        std::fputs("tuxfiles: there is no screen to open the window on\n", stderr);
        return 1;
    }
    QQuickStyle::setStyle(QStringLiteral("Basic"));  // it draws itself, the same in every desktop
    QApplication app(argc, argv);
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icon.svg")));
    if (QIcon::themeName().isEmpty() || QIcon::themeName() == QLatin1String("hicolor"))
        QIcon::setThemeName(QStringLiteral("Adwaita"));
    QCommandLineParser words;
    words.addHelpOption();
    words.addVersionOption();
    words.addPositionalArgument(QStringLiteral("folders"), QStringLiteral("The folders to open, each one in its tab. Also computer: and trash:."), QStringLiteral("[folders...]"));
    words.process(app);

    QLoggingCategory::setFilterRules(QStringLiteral("qt.qml.usedbeforedeclared=false"));
    Q_INIT_RESOURCE(core);
    QQuickWindow::setDefaultAlphaBuffer(true);  // the window may be seen through
    Style style;
    App own(words.positionalArguments());
    Work work;
    Places places;
    Server servers;
    Haze haze;
    Update update(QStringLiteral(VERSION), QStringLiteral(BUILD));
    qmlRegisterType<Folder>("TuxFiles", 1, 0, "Folder");
    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("icon"), new Icons);
    engine.addImageProvider(QStringLiteral("glyph"), new Glyphs);
    engine.rootContext()->setContextProperty(QStringLiteral("app"), &own);
    engine.rootContext()->setContextProperty(QStringLiteral("work"), &work);
    engine.rootContext()->setContextProperty(QStringLiteral("newcomer"), &update);
    engine.rootContext()->setContextProperty(QStringLiteral("haze"), &haze);
    engine.rootContext()->setContextProperty(QStringLiteral("skin"), &style);
    engine.rootContext()->setContextProperty(QStringLiteral("places"), &places);
    engine.rootContext()->setContextProperty(QStringLiteral("servers"), &servers);
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;
    update.start();
    return QApplication::exec();
}
