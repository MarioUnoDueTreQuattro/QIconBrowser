#pragma once

#include "IconEntry.h"

#include <QList>
#include <QString>

namespace qib {

    class IconCache
    {
    public:
        static QString cacheFilePath(const QString &theme);

        static bool load(const QString &theme, QList<IconEntry> &out);
        static bool save(const QString &theme, const QList<IconEntry> &entries);

        // Ritorna true se la cache è valida (mtime dei temi invariati).
        static bool isValid(const QString &theme);
        static void invalidate(const QString &theme);
    };

} // namespace qib
