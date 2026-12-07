#include "Accounts.h"
#include "Config.h"
#include "Game.h"
#include "Loaders.h"
#include "Instances.h"
#include "Modrinth.h"
#include "Net.h"
#include "Theme.h"
#include "Versions.h"

#include <QCommandLineParser>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

int main(int argc, char *argv[]) {
    QQuickWindow::setDefaultAlphaBuffer(true); // transparent, rounded frameless window
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("EnkaLauncher"));
    app.setApplicationVersion(QStringLiteral("1.0.0"));
    QQuickStyle::setStyle(QStringLiteral("Basic")); // lightest style; every control is custom-skinned

    QCommandLineParser cli;
    QCommandLineOption shot("screenshot", "Save a screenshot after startup and quit (dev).", "file");
    QCommandLineOption shotPage("page", "Page index for --screenshot.", "n", "0");
    cli.addOption(shot);
    cli.addOption(shotPage);
    cli.process(app);

    Net::init(&app);

    app.setWindowIcon(QIcon(QStringLiteral(":/qt/qml/EnkaLauncher/assets/cat.png")));

    Config config;
    Theme theme(&config);
    const int fid = QFontDatabase::addApplicationFont(QStringLiteral(":/qt/qml/EnkaLauncher/assets/TTRuns-Bold.ttf"));
    if (fid >= 0 && !QFontDatabase::applicationFontFamilies(fid).isEmpty())
        theme.setHeadFamily(QFontDatabase::applicationFontFamilies(fid).first());
    VersionModel versions(&config);
    InstanceModel instances(&config);
    AccountManager accounts(&config);
    Loaders loaders;
    Game game(&config, &instances, &versions, &accounts, &loaders);
    ModsModel mods(&config, &instances);

    QQmlApplicationEngine engine;
    QQmlContext *ctx = engine.rootContext();
    ctx->setContextProperty("Config", &config);
    ctx->setContextProperty("Theme", &theme);
    ctx->setContextProperty("Versions", &versions);
    ctx->setContextProperty("Instances", &instances);
    ctx->setContextProperty("Game", &game);
    ctx->setContextProperty("Mods", &mods);
    ctx->setContextProperty("Accounts", &accounts);
    ctx->setContextProperty("Loaders", &loaders);
    ctx->setContextProperty("StartPage", cli.value(shotPage).toInt());

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/EnkaLauncher/qml/Main.qml")));
    if (engine.rootObjects().isEmpty()) return 1;

    if (cli.isSet(shot)) {
        auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        const QString file = cli.value(shot);
        QTimer::singleShot(2500, &app, [win, file] {
            win->grabWindow().save(file);
            QCoreApplication::quit();
        });
    }
    return app.exec();
}
