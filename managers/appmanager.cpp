#include "appmanager.h"

#include <QDesktopServices>
#include <QUrl>
#include <QtConcurrent/QtConcurrentRun>

AppManager* AppManager::instance() {
    static AppManager singleton;
    return &singleton;
}

AppManager::AppManager(QObject *parent)
    : QObject(parent)
{
    // Called when scan completes
    connect(&m_watcher, &QFutureWatcher<QVector<AppInfo>>::finished,
            this, [this]() {

                const QVector<AppInfo> apps = m_watcher.result();

                m_model.setApps(apps);

                m_scanning = false;
                emit scanningChanged();
            });
}

SteamItemListModel *AppManager::model()
{
    return &m_model;
}

bool AppManager::scanning() const
{
    return m_scanning;
}

void AppManager::scan()
{
    if (m_scanning)
        return;

    m_scanning = true;
    emit scanningChanged();

    // Run scan in background thread
    auto future = QtConcurrent::run([this]() {
        return m_util.scan();
    });

    m_watcher.setFuture(future);
}

void AppManager::openFolder(const QString &path)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}