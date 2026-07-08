#include "managers/steammanager.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setWindowIcon(QIcon(":/assets/icons/barrysteamcleaner.svg"));

    QQmlApplicationEngine engine;

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection
        );

    qmlRegisterSingletonType<SteamManager>(
        "BarrySteamCleaner", 1, 0, "SteamManager",
        [](QQmlEngine*, QJSEngine*) -> QObject* {
            auto* instance = SteamManager::instance();
            QQmlEngine::setObjectOwnership(instance, QQmlEngine::CppOwnership);
            return instance;
        }
    );

    engine.loadFromModule("BarrySteamCleaner", "Main");

    return app.exec();
}