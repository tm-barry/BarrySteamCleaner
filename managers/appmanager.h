#ifndef APPMANAGER_H
#define APPMANAGER_H

#pragma once

#include "models/steamitemlistmodel.h"
#include "utils/steamutil.h"

#include <QObject>
#include <QFutureWatcher>

class AppManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY(SteamItemListModel* model READ model CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString busyMessage READ busyMessage NOTIFY busyChanged)

public:
    static AppManager* instance();

    Q_INVOKABLE void scan();
    Q_INVOKABLE void openFolder(const QString &path);
    Q_INVOKABLE void openFolders(const QStringList &paths);
    Q_INVOKABLE void deleteSelectedCompatData();
    Q_INVOKABLE void deleteSelectedShaderCache();

    SteamItemListModel *model();
    bool busy() const;
    QString busyMessage() const;

signals:
    void busyChanged();

private:
    explicit AppManager(QObject *parent = nullptr);

    SteamUtil m_util;
    SteamItemListModel m_model;
    bool m_busy = false;
    QString m_busyMessage;
    QFutureWatcher<QVector<AppInfo>> m_scanWatcher;
    QFutureWatcher<void> m_deleteWatcher;

    void setBusy(bool value, const QString &message = QString());
    void deleteFolders(const QStringList &paths, const QString &message);
};

#endif // APPMANAGER_H