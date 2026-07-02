#ifndef STEAMUTIL_H
#define STEAMUTIL_H

#pragma once

#include "appinfo.h"

#include <QObject>
#include <QDir>
#include <QFile>
#include <QHash>

class SteamUtil {
public:
    QVector<AppInfo> scan();

private:
    QString findSteamRoot();
    QString findShortcutsFile(const QString &steamRoot);
    QStringList findLibraryFolders(const QString &steamRoot);

    QHash<QString, AppInfo> parseNonSteamGames(const QString &path);
    QHash<QString, AppInfo> parseSteamManifests(const QString &steamAppsPath);
    quint64 folderSize(const QString &path);

    static QString lookupFromSteamAPI(const QString &appId);
    static QString resolveAppName(const QString &steamRoot, const QString &appId);

    static QHash<QString, QString> s_nameCache;
};

#endif // STEAMUTIL_H
