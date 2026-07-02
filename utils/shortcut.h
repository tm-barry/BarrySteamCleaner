#ifndef SHORTCUT_H
#define SHORTCUT_H

#pragma once

#include <QString>
#include <QVector>

struct Shortcut
{
    quint32 appId = 0;
    QString appName;
    QString exe;
    QString startDir;
    QString icon;
    QString shortcutPath;
    QString launchOptions;

    bool isHidden = false;
    bool allowDesktopConfig = false;
    bool allowOverlay = false;
    bool openVR = false;
    bool devkit = false;

    QString devkitGameID;
    quint32 devkitOverrideAppID = 0;
    quint32 lastPlayTime = 0;

    QString flatpakAppID;
    QString sortAs;

    QVector<QString> tags;
};

#endif // SHORTCUT_H
