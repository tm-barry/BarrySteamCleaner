#ifndef STEAMITEMLISTMODEL_H
#define STEAMITEMLISTMODEL_H

#pragma once

#include <QAbstractListModel>
#include "utils/appinfo.h"

class SteamItemListModel : public QAbstractListModel
{
    Q_OBJECT

    Q_PROPERTY(Filter filter READ filter WRITE setFilter NOTIFY filterChanged)

public:
    enum Filter {
        All,
        HasData,
        Steam,
        NonSteam,
        Orphan
    };
    Q_ENUM(Filter)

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

    Filter filter() const { return m_filter; }
    void setFilter(Filter filter);

signals:
    void filterChanged();

private:
    QVector<AppInfo> m_allApps;
    QVector<AppInfo> m_apps;
    Filter m_filter = All;

    void applyFilter();
};

#endif // STEAMITEMLISTMODEL_H
