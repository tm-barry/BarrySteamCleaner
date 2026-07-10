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
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanningChanged)

public:
    static AppManager* instance();

    Q_INVOKABLE void scan();
    Q_INVOKABLE void openFolder(const QString &path);

    SteamItemListModel *model();
    bool scanning() const;

signals:
    void scanningChanged();

private:
    explicit AppManager(QObject *parent = nullptr);

    SteamUtil m_util;
    SteamItemListModel m_model;
    bool m_scanning = false;
    QFutureWatcher<QVector<AppInfo>> m_watcher;
};

#endif // APPMANAGER_H