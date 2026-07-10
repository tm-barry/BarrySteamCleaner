#include "steammanager.h"

#include <QDesktopServices>
#include <QUrl>
#include <QtConcurrent/QtConcurrentRun>

SteamManager* SteamManager::instance() {
    static SteamManager singleton;
    return &singleton;
}

SteamManager::SteamManager(QObject *parent)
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

SteamItemListModel *SteamManager::model()
{
    return &m_model;
}

bool SteamManager::scanning() const
{
    return m_scanning;
}

void SteamManager::scan()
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

void SteamManager::openFolder(const QString &path)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}