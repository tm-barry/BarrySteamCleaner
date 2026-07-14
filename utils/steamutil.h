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
    QStringList findSteamRoots();
    QString findShortcutsFile(const QString &steamRoot);
    QStringList findLibraryFolders(const QString &steamRoot);

    QHash<QString, AppInfo> parseNonSteamGames(const QString &path);
    QHash<QString, AppInfo> parseSteamManifests(const QString &steamAppsPath);
    quint64 folderSize(const QString &path);

    static QString lookupFromSteamAPI(const QString &appId);
    static QString resolveAppName(const QString &appId);
    static QString normalizePath(const QString &path);

    static QHash<QString, QString> s_nameCache;
};

#endif // STEAMUTIL_H
