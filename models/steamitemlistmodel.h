#ifndef STEAMITEMLISTMODEL_H
#define STEAMITEMLISTMODEL_H

#pragma once

#include <QAbstractListModel>
#include "utils/appinfo.h"

class SteamItemListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Roles {
        AppIdRole = Qt::UserRole + 1,
        NameRole,
        TypeRole,
        InstalledRole,
        InstallDirRole,
        InstallSizeRole,
        ShaderSizeRole,
        CompatSizeRole,
        HasShaderCacheRole,
        HasCompatDataRole
    };

    explicit SteamItemListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setApps(QVector<AppInfo> apps);

private:
    QVector<AppInfo> m_apps;
};

#endif // STEAMITEMLISTMODEL_H
