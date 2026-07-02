#include "steamitemlistmodel.h"

#include <QCollator>

SteamItemListModel::SteamItemListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int SteamItemListModel::rowCount(const QModelIndex &) const
{
    return m_apps.size();
}

QVariant SteamItemListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return {};

    const AppInfo &app = m_apps.at(index.row());

    switch (role) {
    case AppIdRole:
        return app.appId;
    case NameRole:
        return app.name;
    case TypeRole:
        return static_cast<int>(app.type);
    case InstalledRole:
        return app.installed;
    case InstallDirRole:
        return app.installDir;
    case InstallSizeRole:
        return static_cast<qulonglong>(app.installSize);
    case ShaderSizeRole:
        return static_cast<qulonglong>(app.shaderSize);
    case CompatSizeRole:
        return static_cast<qulonglong>(app.compatSize);
    case HasShaderCacheRole:
        return app.hasShaderCache;
    case HasCompatDataRole:
        return app.hasCompatData;
    default:
        return {};
    }
}

QHash<int, QByteArray> SteamItemListModel::roleNames() const
{
    return {
        {AppIdRole, "appId"},
        {NameRole, "name"},
        {TypeRole, "type"},
        {InstalledRole, "installed"},
        {InstallDirRole, "installDir"},
        {InstallSizeRole, "installSize"},
        {ShaderSizeRole, "shaderSize"},
        {CompatSizeRole, "compatSize"},
        {HasShaderCacheRole, "hasShaderCache"},
        {HasCompatDataRole, "hasCompatData"}
    };
}

void SteamItemListModel::setApps(QVector<AppInfo> apps)
{
    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    std::sort(apps.begin(), apps.end(),
      [&collator](const AppInfo &a, const AppInfo &b)
      {
          return collator.compare(a.name, b.name) < 0;
      });

    beginResetModel();
    m_apps = std::move(apps);
    endResetModel();
}
