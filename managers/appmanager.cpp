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
    connect(&m_scanWatcher, &QFutureWatcher<QVector<AppInfo>>::finished,
            this, [this]() {
                const QVector<AppInfo> apps = m_scanWatcher.result();
                m_model.setApps(apps);
                setBusy(false);
            });

    // Called when delete completes
    connect(&m_deleteWatcher, &QFutureWatcher<void>::finished,
            this, [this]() {
                m_model.deselectAll();
                setBusy(false);
                scan();
            });
}

SteamItemListModel *AppManager::model()
{
    return &m_model;
}

bool AppManager::busy() const
{
    return m_busy;
}

QString AppManager::busyMessage() const
{
    return m_busyMessage;
}

void AppManager::scan()
{
    if (m_busy)
        return;

    setBusy(true, "Scanning Steam Libraries...");

    // Run scan in background thread
    auto future = QtConcurrent::run([this]() {
        return m_util.scan();
    });

    m_scanWatcher.setFuture(future);
}

void AppManager::openFolder(const QString &path)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void AppManager::openFolders(const QStringList &paths)
{
    for (const QString &path : paths) {
        if (QDir(path).exists()) {
            openFolder(path);
        }
    }
}

void AppManager::deleteSelectedCompatData()
{
    if(m_model.selectedHasCompatData())
    {
        deleteFolders(
            m_model.selectedCompatDataPaths(),
            tr("Deleting compatdata...")
            );
    }
}

void AppManager::deleteSelectedShaderCache()
{
    if(m_model.selectedHasShaderCache())
    {
        deleteFolders(
            m_model.selectedShaderCachePaths(),
            tr("Deleting shadercache...")
            );
    }
}

void AppManager::setBusy(bool value, const QString &message)
{
    m_busy = value;
    m_busyMessage = value ? message : QString();
    emit busyChanged();
}

void AppManager::deleteFolders(const QStringList &paths,
                               const QString &message)
{
    if (m_busy || paths.isEmpty())
        return;

    setBusy(true, message);

    auto future = QtConcurrent::run([paths]() {
        for (const QString &path : paths) {
            QDir dir(path);

            if (dir.exists())
                dir.removeRecursively();
        }
    });

    m_deleteWatcher.setFuture(future);
}