#include "shortcutparser.h"

#include <QFile>
#include <QtEndian>
#include <QDebug>

QVector<Shortcut> ShortcutParser::readShortcuts(const QString &filePath)
{
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly))
        return {};

    QByteArray data = f.readAll();
    int pos = 0;

    // root type must be Dictionary
    if (pos >= data.size())
        return {};

    quint8 rootType = (quint8)data[pos++];
    QString rootKey = readCString(data, pos);

    if (rootType != Dictionary || rootKey != "shortcuts") {
        qWarning() << "Invalid shortcuts.vdf root";
        return {};
    }

    return parseRoot(data, pos);
}

QVector<Shortcut> ShortcutParser::parseRoot(const QByteArray &data, int &pos)
{
    QVector<Shortcut> result;

    while (pos < data.size()) {

        quint8 type = (quint8)data[pos++];

        if (type == End)
            break;

        if (type != Dictionary) {
            qWarning() << "Expected dictionary";
            return result;
        }

        readCString(data, pos); // shortcut index ("0", "1", ...)

        result.append(parseShortcut(data, pos));
    }

    return result;
}

Shortcut ShortcutParser::parseShortcut(const QByteArray &data, int &pos)
{
    Shortcut sc;

    while (pos < data.size()) {

        quint8 type = (quint8)data[pos++];

        if (type == End)
            break;

        QString key = readCString(data, pos);

        switch (type) {

        case String: {
            QString val = readCString(data, pos);
            assignString(sc, key, val);
            break;
        }

        case Int32: {
            qint32 val = readInt32(data, pos);
            assignInt(sc, key, val);
            break;
        }

        case Dictionary: {
            if (key == "tags") {
                sc.tags = parseTags(data, pos);
            } else {
                skipDictionary(data, pos);
            }
            break;
        }

        default:
            qWarning() << "Unknown type:" << type << "key:" << key;
            break;
        }
    }

    return sc;
}

QVector<QString> ShortcutParser::parseTags(const QByteArray &data, int &pos)
{
    QVector<QString> tags;

    while (pos < data.size()) {

        quint8 type = (quint8)data[pos++];

        if (type == End)
            break;

        if (type != String)
            break;

        readCString(data, pos); // key (ignored)
        tags.append(readCString(data, pos));
    }

    return tags;
}

void ShortcutParser::skipDictionary(const QByteArray &data, int &pos)
{
    while (pos < data.size()) {

        quint8 type = (quint8)data[pos++];

        if (type == End)
            break;

        readCString(data, pos);

        switch (type) {
        case String:
            readCString(data, pos);
            break;
        case Int32:
            pos += 4;
            break;
        case Dictionary:
            skipDictionary(data, pos);
            break;
        default:
            break;
        }
    }
}

QString ShortcutParser::readCString(const QByteArray &data, int &pos)
{
    int start = pos;

    while (pos < data.size() && data[pos] != '\0')
        ++pos;

    QString s = QString::fromUtf8(data.mid(start, pos - start));

    if (pos < data.size())
        ++pos;

    return s;
}

qint32 ShortcutParser::readInt32(const QByteArray &data, int &pos)
{
    qint32 v = 0;
    memcpy(&v, data.constData() + pos, 4);
    pos += 4;
    return qFromLittleEndian(v);
}

void ShortcutParser::assignString(Shortcut &sc, const QString &key, const QString &val)
{
    if (key == "AppName" || key == "appname") sc.appName = val;
    else if (key == "Exe") sc.exe = val;
    else if (key == "StartDir") sc.startDir = val;
    else if (key == "icon") sc.icon = val;
    else if (key == "ShortcutPath") sc.shortcutPath = val;
    else if (key == "LaunchOptions") sc.launchOptions = val;
    else if (key == "FlatpakAppID") sc.flatpakAppID = val;
    else if (key == "sortas") sc.sortAs = val;
    else if (key == "DevkitGameID") sc.devkitGameID = val;
}

void ShortcutParser::assignInt(Shortcut &sc, const QString &key, qint32 val)
{
    if (key == "appid") {
        sc.appId = static_cast<quint32>(val);
    }
    else if (key == "IsHidden") {
        sc.isHidden = (val != 0);
    }
    else if (key == "AllowDesktopConfig") {
        sc.allowDesktopConfig = (val != 0);
    }
    else if (key == "AllowOverlay") {
        sc.allowOverlay = (val != 0);
    }
    else if (key == "OpenVR") {
        sc.openVR = (val != 0);
    }
    else if (key == "Devkit") {
        sc.devkit = (val != 0);
    }
    else if (key == "DevkitOverrideAppID") {
        sc.devkitOverrideAppID = static_cast<quint32>(val);
    }
    else if (key == "LastPlayTime") {
        sc.lastPlayTime = static_cast<quint32>(val);
    }
}