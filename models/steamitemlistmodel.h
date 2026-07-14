#ifndef STEAMITEMLISTMODEL_H
#define STEAMITEMLISTMODEL_H

#pragma once

#include <QAbstractListModel>
#include "utils/appinfo.h"

class SteamItemListModel : public QAbstractListModel
{
    Q_OBJECT

    Q_PROPERTY(Filter filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(SortBy sortBy READ sortBy WRITE setSortBy NOTIFY sortByChanged)
    Q_PROPERTY(bool sortDescending READ sortDescending WRITE setSortDescending NOTIFY sortDescendingChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY selectedChanged)
    Q_PROPERTY(qulonglong selectedCompatSize READ selectedCompatSize NOTIFY selectedChanged)
    Q_PROPERTY(bool selectedHasCompatData READ selectedHasCompatData NOTIFY selectedChanged)
    Q_PROPERTY(qulonglong selectedShaderSize READ selectedShaderSize NOTIFY selectedChanged)
    Q_PROPERTY(bool selectedHasShaderCache READ selectedHasShaderCache NOTIFY selectedChanged)

public:
    enum Filter {
        All,
        HasData,
        Steam,
        NonSteam,
        Orphan
    };
    Q_ENUM(Filter)

    enum SortBy {
        Name,
        AppId,
        CompatSize,
        ShaderSize
    };
    Q_ENUM(SortBy)

    enum Roles {
        AppIdRole = Qt::UserRole + 1,
        NameRole,
        TypeRole,
        InstalledRole,
        InstallDirRole,
        InstallSizeRole,
        ShaderCachePathRole,
        CompatDataPathRole,
        ShaderSizeRole,
        CompatSizeRole,
        HasShaderCacheRole,
        HasCompatDataRole,
        SelectedRole
    };

    explicit SteamItemListModel(QObject *parent = nullptr);

    Q_INVOKABLE QVariantMap get(int row) const;
    Q_INVOKABLE int count() const;
    Q_INVOKABLE QStringList appIds() const;
    Q_INVOKABLE void toggleSelected(const QString &appId);
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void deselectAll();
    Q_INVOKABLE bool isSelected(const QString &appId) const;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void setApps(QVector<AppInfo> apps);

    Filter filter() const { return m_filter; }
    void setFilter(Filter filter);

    SortBy sortBy() const { return m_sortBy; }
    void setSortBy(SortBy sortBy);

    bool sortDescending() const { return m_sortDescending; }
    void setSortDescending(bool sortDescending);

    int selectedCount() const;
    qulonglong selectedCompatSize() const;
    bool selectedHasCompatData() const;
    qulonglong selectedShaderSize() const;
    bool selectedHasShaderCache() const;
    QStringList selectedCompatDataPaths() const;
    QStringList selectedShaderCachePaths() const;

signals:
    void filterChanged();
    void sortByChanged();
    void sortDescendingChanged();
    void countChanged();
    void selectedChanged();

private:
    QVector<AppInfo> m_allApps;
    QVector<AppInfo> m_apps;
    QSet<QString> m_selectedApps;
    Filter m_filter = Orphan;
    SortBy m_sortBy = Name;
    bool m_sortDescending = false;
    void rebuild();
};

#endif // STEAMITEMLISTMODEL_H
