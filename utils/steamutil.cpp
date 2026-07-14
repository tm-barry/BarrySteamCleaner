#include "steamutil.h"
#include "utils/shortcut.h"
#include "utils/shortcutparser.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QVariantMap>
#include <QRegularExpression>
#include <QtEndian>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonObject>

QHash<QString, QString> SteamUtil::s_nameCache;

// ------------------------------
// Find Steam roots
// ------------------------------
QStringList SteamUtil::findSteamRoots()
{
    const QString home = QDir::homePath();

    QStringList candidates {
        home + "/.local/share/Steam",
        home + "/.steam/steam",
        home + "/.var/app/com.valvesoftware.Steam/data/Steam",
        home + "/snap/steam/common/.local/share/Steam"
    };

    QSet<QString> roots;

    for (const QString &candidate : candidates) {

        QDir dir(candidate);

        if (!dir.exists())
            continue;

        QString path = dir.canonicalPath();

        if (path.isEmpty())
            path = dir.absolutePath();

        roots.insert(path);
    }

    return roots.values();
}

// ------------------------------
// Parse Non-Steam shortcuts
// ------------------------------
QHash<QString, AppInfo> SteamUtil::parseNonSteamGames(const QString &path)
{
    QHash<QString, AppInfo> result;

    const QVector<Shortcut> shortcuts =
        ShortcutParser::readShortcuts(path);

    for (const Shortcut &sc : shortcuts) {
        AppInfo app;
        app.type = AppInfo::Type::Shortcut;
        app.name = sc.appName;
        app.exePath = sc.exe;
        app.startDir = sc.startDir;
        app.appId = QString::number(sc.appId);
        app.installed = true;

        result.insert(app.appId, app);
    }

    return result;
}

// ------------------------------
// Parse Steam manifests
// ------------------------------
QHash<QString, AppInfo> SteamUtil::parseSteamManifests(const QString &steamAppsPath)
{
    QHash<QString, AppInfo> result;

    static const QRegularExpression idRe("\"appid\"\\s+\"(\\d+)\"");
    static const QRegularExpression nameRe("\"name\"\\s+\"([^\"]+)\"");
    static const QRegularExpression dirRe("\"installdir\"\\s+\"([^\"]+)\"");
    static const QRegularExpression sizeRe("\"SizeOnDisk\"\\s+\"(\\d+)\"");

    QDir dir(steamAppsPath);
    const QStringList files =
        dir.entryList(QStringList() << "appmanifest_*.acf");

    for (const QString &file : files) {

        QFile f(dir.filePath(file));
        if (!f.open(QIODevice::ReadOnly))
            continue;

        const QString content = f.readAll();

        auto idMatch = idRe.match(content);
        if (!idMatch.hasMatch())
            continue;

        AppInfo info;

        info.appId = idMatch.captured(1);
        info.type = AppInfo::Type::Steam;

        if (auto m = nameRe.match(content); m.hasMatch())
            info.name = m.captured(1);

        if (auto m = dirRe.match(content); m.hasMatch())
            info.installDir = m.captured(1);

        if (auto m = sizeRe.match(content); m.hasMatch())
            info.installSize = m.captured(1).toULongLong();

        result.insert(info.appId, info);
    }

    return result;
}

// ------------------------------
// Find shortcuts file
// ------------------------------
QString SteamUtil::findShortcutsFile(const QString &steamRoot)
{
    const QString base = steamRoot + "/userdata";

    QDir userdata(base);
    const auto users = userdata.entryList(QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QString &user : users) {

        const QString path =
            base + "/" + user + "/config/shortcuts.vdf";

        if (QFile::exists(path))
            return path;
    }

    return {};
}

// ------------------------------
// Find library folders
// ------------------------------
QStringList SteamUtil::findLibraryFolders(const QString &steamRoot)
{
    QSet<QString> libs;

    auto addLibrary = [&](const QString &basePath) {

        QDir steamApps(basePath + "/steamapps");

        QString path = steamApps.canonicalPath();

        if (path.isEmpty())
            path = steamApps.absolutePath();

        if (QDir(path).exists())
            libs.insert(path);
    };


    // Default library
    addLibrary(steamRoot);


    static const QRegularExpression pathRe(
        "\"path\"\\s+\"([^\"]+)\""
        );


    const QString vdfPath =
        steamRoot + "/steamapps/libraryfolders.vdf";


    QFile f(vdfPath);

    if (f.open(QIODevice::ReadOnly)) {

        const QString data = f.readAll();

        auto it = pathRe.globalMatch(data);

        while (it.hasNext()) {

            const QString libraryRoot =
                it.next().captured(1);

            addLibrary(libraryRoot);
        }
    }


    return libs.values();
}

// ------------------------------
// Folder size
// ------------------------------
quint64 SteamUtil::folderSize(const QString &path)
{
    quint64 size = 0;
    QVector<QString> stack;
    stack.push_back(path);

    while (!stack.isEmpty()) {

        const QString current = stack.takeLast();
        QDir dir(current);

        if (!dir.exists())
            continue;

        const QFileInfoList list =
            dir.entryInfoList(QDir::Files |
                              QDir::Dirs |
                              QDir::NoDotAndDotDot |
                              QDir::NoSymLinks);

        for (const QFileInfo &info : list) {

            if (info.isFile()) {
                size += info.size();
            }
            else if (info.isDir()) {
                stack.push_back(info.filePath());
            }
        }
    }

    return size;
}

// ------------------------------
// Resolve Names
// ------------------------------
QString SteamUtil::lookupFromSteamAPI(const QString &appId)
{
    QNetworkAccessManager manager;

    const QUrl url(
        QString("https://store.steampowered.com/api/appdetails?appids=%1")
            .arg(appId)
        );

    QNetworkRequest req(url);
    QNetworkReply *reply = manager.get(req);

    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished,
                     &loop, &QEventLoop::quit);
    loop.exec();

    if (reply->error() != QNetworkReply::NoError) {
        reply->deleteLater();
        return {};
    }

    const auto json = QJsonDocument::fromJson(reply->readAll());
    reply->deleteLater();

    if (!json.isObject())
        return {};

    const auto root = json.object().value(appId).toObject();
    if (!root.value("success").toBool())
        return {};

    const auto data = root.value("data").toObject();
    return data.value("name").toString();
}

QString SteamUtil::resolveAppName(const QString &appId)
{
    if (s_nameCache.contains(appId))
        return s_nameCache.value(appId);

    QString name = lookupFromSteamAPI(appId);

    if (!name.isEmpty()) {
        s_nameCache.insert(appId, name);
        return name;
    }

    name = QString("Unknown (%1)").arg(appId);
    s_nameCache.insert(appId, name);

    return name;
}

QString SteamUtil::normalizePath(const QString &path)
{
    QDir dir(path);

    QString result = dir.canonicalPath();

    if (result.isEmpty())
        result = dir.absolutePath();

    return result;
}

// ------------------------------
// Main Scan
// ------------------------------
QVector<AppInfo> SteamUtil::scan()
{
    const QStringList possibleRoots = findSteamRoots();

    QStringList steamRoots;

    for (const QString &root : possibleRoots) {

        if (QFile::exists(
                root + "/steamapps/libraryfolders.vdf") ||
            QFile::exists(
                root + "/steamapps/appmanifest_0.acf")) {

            steamRoots.append(root);
        }
    }

    if (steamRoots.isEmpty())
        return {};

    QHash<QString, AppInfo> apps;
    QSet<QString> libraries;

    // Find all Steam libraries
    for (const QString &steamRoot : steamRoots) {

        if (!QDir(steamRoot).exists())
            continue;

        const QStringList steamLibraries =
            findLibraryFolders(steamRoot);

        for (const QString &lib : steamLibraries)
            libraries.insert(lib);
    }

    // Steam games
    for (const QString &lib : libraries) {

        const auto steamApps =
            parseSteamManifests(lib);

        for (auto it = steamApps.cbegin();
             it != steamApps.cend();
             ++it)
        {
            AppInfo app = it.value();
            app.libraryPath = lib;

            auto existing = apps.find(app.appId);

            if (existing == apps.end()) {
                apps.insert(app.appId, app);
            }
            else {

                existing->installSize =
                    qMax(existing->installSize, app.installSize);

                if (existing->name.isEmpty())
                    existing->name = app.name;

                if (!app.libraryPath.isEmpty() &&
                    existing->libraryPath.isEmpty()) {

                    existing->libraryPath = app.libraryPath;
                }
            }
        }
    }

    // Non-Steam shortcuts
    for (const QString &steamRoot : steamRoots) {

        const QString shortcutsFile =
            findShortcutsFile(steamRoot);

        if (shortcutsFile.isEmpty())
            continue;

        const auto shortcutApps =
            parseNonSteamGames(shortcutsFile);

        for (auto it = shortcutApps.cbegin();
             it != shortcutApps.cend();
             ++it)
        {
            if (!apps.contains(it.key()))
                apps.insert(it.key(), it.value());
        }
    }

    // Scan compatdata/shadercache
    for (const QString &lib : libraries) {

        QDir shader(lib + "/shadercache");
        QDir compat(lib + "/compatdata");


        // Shader cache
        if (shader.exists()) {

            const QStringList shaderIds =
                shader.entryList(
                    QDir::Dirs |
                    QDir::NoDotAndDotDot
                    );

            for (const QString &appId : shaderIds) {

                auto it = apps.find(appId);

                if (it == apps.end()) {

                    AppInfo orphan;
                    orphan.appId = appId;
                    orphan.name = resolveAppName(appId);
                    orphan.type = AppInfo::Type::Orphan;

                    it = apps.insert(appId, orphan);
                }

                const QString path =
                    normalizePath(shader.filePath(appId));

                if (!it->shaderCachePaths.contains(path)) {

                    it->shaderCachePaths.append(path);

                    it->shaderSize +=
                        folderSize(path);
                }
            }
        }

        // Compatdata
        if (compat.exists()) {

            const QStringList compatIds =
                compat.entryList(
                    QDir::Dirs |
                    QDir::NoDotAndDotDot
                    );

            for (const QString &appId : compatIds) {

                auto it = apps.find(appId);

                if (it == apps.end()) {

                    AppInfo orphan;
                    orphan.appId = appId;
                    orphan.name = resolveAppName(appId);
                    orphan.type = AppInfo::Type::Orphan;

                    it = apps.insert(appId, orphan);
                }

                const QString path =
                    normalizePath(compat.filePath(appId));

                if (!it->compatDataPaths.contains(path)) {

                    it->compatDataPaths.append(path);

                    it->compatSize +=
                        folderSize(path);
                }
            }
        }
    }

    // Results
    QVector<AppInfo> result;
    result.reserve(apps.size());

    for (auto it = apps.cbegin();
         it != apps.cend();
         ++it)
    {
        result.push_back(it.value());
    }

    return result;
}