#include "managers/appmanager.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QtQuickControls2/QQuickStyle>

#ifndef APP_VERSION
#define APP_VERSION "0.0.0"
#endif

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle("Fusion");
    app.setOrganizationName("tm-barry");
    app.setApplicationName("BarrySteamCleaner");
    app.setApplicationVersion(APP_VERSION);
    app.setWindowIcon(QIcon(":/assets/icons/barrysteamcleaner.svg"));

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("AppName", app.applicationName());
    engine.rootContext()->setContextProperty("AppVersion", app.applicationVersion());

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection
        );

    qmlRegisterSingletonType<AppManager>(
        "BarrySteamCleaner", 1, 0, "AppManager",
        [](QQmlEngine*, QJSEngine*) -> QObject* {
            auto* instance = AppManager::instance();
            QQmlEngine::setObjectOwnership(instance, QQmlEngine::CppOwnership);
            return instance;
        }
    );

    engine.loadFromModule("BarrySteamCleaner", "Main");

    return app.exec();
}