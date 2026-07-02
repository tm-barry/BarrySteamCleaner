#ifndef SHORTCUTPARSER_H
#define SHORTCUTPARSER_H

#pragma once

#include "shortcut.h"
#include <QString>
#include <QVector>
#include <QByteArray>

class ShortcutParser
{
public:
    static QVector<Shortcut> readShortcuts(const QString &filePath);

private:
    enum VdfType : quint8 {
        Dictionary = 0x00,
        String     = 0x01,
        Int32      = 0x02,
        End        = 0x08
    };

    static QString readCString(const QByteArray &data, int &pos);
    static qint32 readInt32(const QByteArray &data, int &pos);

    static QVector<Shortcut> parseRoot(const QByteArray &data, int &pos);
    static Shortcut parseShortcut(const QByteArray &data, int &pos);

    static QVector<QString> parseTags(const QByteArray &data, int &pos);

    static void skipDictionary(const QByteArray &data, int &pos);

    static void assignString(Shortcut &sc, const QString &key, const QString &val);
    static void assignInt(Shortcut &sc, const QString &key, qint32 val);
};

#endif // SHORTCUTPARSER_H
