#include "steamitemlistmodel.h"

#include <QCollator>

SteamItemListModel::SteamItemListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

QVariantMap SteamItemListModel::get(int row) const
{
    if (row < 0 || row >= m_apps.size())
        return {};

    const AppInfo &app = m_apps[row];

    return {
        { "appId", app.appId },
        { "name", app.name },
        { "type", static_cast<int>(app.type) },
        { "installed", app.installed },
        { "installDir", app.installDir },
        { "installSize", static_cast<qulonglong>(app.installSize) },
        { "shaderCachePath", app.shaderCachePath },
        { "compatDataPath", app.compatDataPath },
        { "shaderSize", static_cast<qulonglong>(app.shaderSize) },
        { "compatSize", static_cast<qulonglong>(app.compatSize) },
        { "hasShaderCache", app.hasShaderCache() },
        { "hasCompatData", app.hasCompatData() }
    };
}

int SteamItemListModel::count() const
{
    return m_apps.size();
}

QStringList SteamItemListModel::appIds() const
{
    QStringList ids;
    ids.reserve(m_apps.size());

    for (const auto &app : m_apps)
        ids.append(app.appId);

    return ids;
}

void SteamItemListModel::toggleSelected(const QString &appId)
{
    if (m_selectedApps.contains(appId))
        m_selectedApps.remove(appId);
    else
        m_selectedApps.insert(appId);

    // Update only this row
    for (int i = 0; i < m_apps.size(); ++i) {
        if (m_apps.at(i).appId == appId) {
            QModelIndex index = createIndex(i, 0);
            emit dataChanged(index, index, {SelectedRole});
            break;
        }
    }

    emit selectedChanged();
}

void SteamItemListModel::selectAll()
{
    for (const auto &app : std::as_const(m_apps)) {
        m_selectedApps.insert(app.appId);
    }

    if (!m_apps.isEmpty()) {
        emit dataChanged(
            index(0, 0),
            index(m_apps.size() - 1, 0),
            {SelectedRole}
            );
    }

    emit selectedChanged();
}

void SteamItemListModel::deselectAll()
{
    for (const auto &app : std::as_const(m_apps)) {
        m_selectedApps.remove(app.appId);
    }

    if (!m_apps.isEmpty()) {
        emit dataChanged(
            index(0, 0),
            index(m_apps.size() - 1, 0),
            {SelectedRole}
            );
    }

    emit selectedChanged();
}

bool SteamItemListModel::isSelected(const QString &appId) const
{
    return m_selectedApps.contains(appId);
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
    case ShaderCachePathRole:
        return app.shaderCachePath;
    case CompatDataPathRole:
        return app.compatDataPath;
    case ShaderSizeRole:
        return static_cast<qulonglong>(app.shaderSize);
    case CompatSizeRole:
        return static_cast<qulonglong>(app.compatSize);
    case HasShaderCacheRole:
        return app.hasShaderCache();
    case HasCompatDataRole:
        return app.hasCompatData();
    case SelectedRole:
        return m_selectedApps.contains(app.appId);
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
        {ShaderCachePathRole, "shaderCachePath"},
        {CompatDataPathRole, "compatDataPath"},
        {ShaderSizeRole, "shaderSize"},
        {CompatSizeRole, "compatSize"},
        {HasShaderCacheRole, "hasShaderCache"},
        {HasCompatDataRole, "hasCompatData"},
        {SelectedRole, "selected"}
    };
}

void SteamItemListModel::setApps(QVector<AppInfo> apps)
{
    m_allApps = std::move(apps);
    rebuild();
}

void SteamItemListModel::rebuild()
{
    QVector<AppInfo> next;
    next.reserve(m_allApps.size());

    // Filter
    for (const auto &app : std::as_const(m_allApps)) {

        switch (m_filter) {

        case All:
            next.push_back(app);
            break;

        case HasData:
            if (app.hasCache())
                next.push_back(app);
            break;

        case Steam:
            if (app.type == AppInfo::Type::Steam)
                next.push_back(app);
            break;

        case NonSteam:
            if (app.type == AppInfo::Type::Shortcut)
                next.push_back(app);
            break;

        case Orphan:
            if (app.type == AppInfo::Type::Orphan)
                next.push_back(app);
            break;
        }
    }

    // Sort
    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    auto lessThan = [&](const AppInfo &a, const AppInfo &b) -> bool
    {
        switch (m_sortBy) {

        case SortBy::Name:
            return collator.compare(a.name, b.name) < 0;

        case SortBy::AppId:
            return a.appId < b.appId;

        case SortBy::CompatSize:
            return a.compatSize < b.compatSize;

        case SortBy::ShaderSize:
            return a.shaderSize < b.shaderSize;

        default:
            return false;
        }
    };

    std::sort(next.begin(), next.end(),
              [&](const AppInfo &a, const AppInfo &b) {
                  return m_sortDescending ? lessThan(b, a)
                                          : lessThan(a, b);
              });

    beginResetModel();
    m_apps = std::move(next);
    endResetModel();
    emit countChanged();
}

void SteamItemListModel::setFilter(Filter filter)
{
    if (m_filter == filter)
        return;

    m_filter = filter;
    emit filterChanged();

    rebuild();
}

void SteamItemListModel::setSortBy(SortBy sortBy)
{
    if (m_sortBy == sortBy)
        return;

    m_sortBy = sortBy;
    emit sortByChanged();

    rebuild();
}

void SteamItemListModel::setSortDescending(bool sortDescending)
{
    if (m_sortDescending == sortDescending)
        return;

    m_sortDescending = sortDescending;
    emit sortDescendingChanged();

    rebuild();
}

int SteamItemListModel::selectedCount() const
{
    return m_selectedApps.size();
}

qulonglong SteamItemListModel::selectedCompatSize() const
{
    qulonglong total = 0;

    for (const auto &app : std::as_const(m_allApps)) {
        if (m_selectedApps.contains(app.appId)) {
            total += app.compatSize;
        }
    }

    return total;
}

bool SteamItemListModel::selectedHasCompatData() const
{
    for (const auto &app : std::as_const(m_allApps)) {
        if (m_selectedApps.contains(app.appId) &&
            app.hasCompatData()) {
            return true;
        }
    }

    return false;
}

qulonglong SteamItemListModel::selectedShaderSize() const
{
    qulonglong total = 0;

    for (const auto &app : std::as_const(m_allApps)) {
        if (m_selectedApps.contains(app.appId)) {
            total += app.shaderSize;
        }
    }

    return total;
}

bool SteamItemListModel::selectedHasShaderCache() const
{
    for (const auto &app : std::as_const(m_allApps)) {
        if (m_selectedApps.contains(app.appId) &&
            app.hasShaderCache()) {
            return true;
        }
    }

    return false;
}

QStringList SteamItemListModel::selectedCompatDataPaths() const
{
    QStringList paths;

    for (const auto &app : std::as_const(m_allApps)) {
        if (m_selectedApps.contains(app.appId) &&
            app.hasCompatData()) {

            paths.append(app.compatDataPath);
        }
    }

    return paths;
}

QStringList SteamItemListModel::selectedShaderCachePaths() const
{
    QStringList paths;

    for (const auto &app : std::as_const(m_allApps)) {
        if (m_selectedApps.contains(app.appId) &&
            app.hasShaderCache()) {

            paths.append(app.shaderCachePath);
        }
    }

    return paths;
}
