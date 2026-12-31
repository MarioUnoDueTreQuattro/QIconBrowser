#include "IconCache.h"
#include "ThemeRegistry.h"

#include <QDataStream>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

namespace qib {

    static const quint32 kCacheVersion = 1;

    QString IconCache::cacheFilePath(const QString &theme)
    {
        const QString dir =
        QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
        QDir().mkpath(dir);
        return dir + QLatin1Char('/') + theme + QStringLiteral(".cache");
    }

    static QByteArray serializeEntry(const IconEntry &e)
    {
        QByteArray data;
        QDataStream s(&data, QIODevice::WriteOnly);
        s << e.name << e.category << e.context << e.theme
        << e.relativePath << e.absolutePath << e.extension
        << e.sizes << QStringList(e.formats.cbegin(), e.formats.cend())
        << e.scalable << e.symbolic << e.indexed
        << e.allPaths;
        return data;
    }

    static bool deserializeEntry(const QByteArray &data, IconEntry &e)
    {
        QDataStream s(data);
        QStringList formats;
        if (!(s >> e.name >> e.category >> e.context >> e.theme
            >> e.relativePath >> e.absolutePath >> e.extension
            >> e.sizes >> formats
            >> e.scalable >> e.symbolic >> e.indexed
            >> e.allPaths))
            return false;
        e.formats = QSet<QString>(formats.cbegin(), formats.cend());
        return true;
    }

    bool IconCache::isValid(const QString &theme)
    {
        const QString path = cacheFilePath(theme);
        const QFileInfo cacheFi(path);
        if (!cacheFi.exists())
            return false;

        // Confronta mtime della cache con mtime di index.theme del tema.
        // Se il tema non ha index.theme, la cache non è valida.
        for (const QString &base : ThemeRegistry::searchBases()) {
            const QString indexFile =
            base + QLatin1Char('/') + theme + QStringLiteral("/index.theme");
            const QFileInfo themeFi(indexFile);
            if (themeFi.exists()) {
                return cacheFi.lastModified() >= themeFi.lastModified();
            }
        }
        return false;
    }

    void IconCache::invalidate(const QString &theme)
    {
        QFile::remove(cacheFilePath(theme));
    }

    bool IconCache::save(const QString &theme, const QList<IconEntry> &entries)
    {
        QFile f(cacheFilePath(theme));
        if (!f.open(QIODevice::WriteOnly))
            return false;

        QDataStream s(&f);
        s << kCacheVersion;
        s << quint32(entries.size());
        for (const IconEntry &e : entries) {
            const QByteArray data = serializeEntry(e);
            s << quint32(data.size());
            f.write(data);
        }
        return true;
    }

    bool IconCache::load(const QString &theme, QList<IconEntry> &out)
    {
        if (!isValid(theme))
            return false;

        QFile f(cacheFilePath(theme));
        if (!f.open(QIODevice::ReadOnly))
            return false;

        QDataStream s(&f);
        quint32 version = 0;
        quint32 count = 0;
        s >> version >> count;
        if (version != kCacheVersion)
            return false;

        out.clear();
        out.reserve(int(count));
        for (quint32 i = 0; i < count; ++i) {
            quint32 len = 0;
            s >> len;
            const QByteArray data = f.read(len);
            if (data.size() != int(len))
                return false;
            IconEntry e;
            if (!deserializeEntry(data, e))
                return false;
            out.append(e);
        }
        return true;
    }

} // namespace qib
