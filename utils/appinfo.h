#pragma once

#include <QString>
#include <QtGlobal>

struct AppInfo
{
    enum class Type {
        Steam,
        Shortcut,
        Orphan
    };

    // Identity
    QString appId;
    QString name;
    Type type = Type::Orphan;

    // Steam installation
    bool installed = false;
    QString installDir;
    quint64 installSize = 0;

    // Non-Steam information
    QString exePath;
    QString startDir;
    QString iconPath;
    QString shortcutPath;
    QString launchOptions;

    // Cache / Proton
    QString shaderCachePath;
    QString compatDataPath;

    quint64 shaderSize = 0;
    quint64 compatSize = 0;

    // Library location
    QString libraryPath;

    // Convenience
    quint64 totalCacheSize() const
    {
        return shaderSize + compatSize;
    }

    bool hasShaderCache() const
    {
        return !shaderCachePath.isEmpty();
    }

    bool hasCompatData() const
    {
        return !compatDataPath.isEmpty();
    }

    bool hasCache() const
    {
        return hasShaderCache() || hasCompatData();
    }

    bool isSteamGame() const
    {
        return type == Type::Steam;
    }

    bool isShortcut() const
    {
        return type == Type::Shortcut;
    }

    bool isOrphan() const
    {
        return type == Type::Orphan;
    }
};