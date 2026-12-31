#include "IconScanner.h"
#include "ThemeRegistry.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QHash>
#include <QIcon>
#include <algorithm>

namespace qib
{

static const QStringList kFilters =
{
    QStringLiteral("*.png"), QStringLiteral("*.svg"),
    QStringLiteral("*.svgz"), QStringLiteral("*.xpm")
};

IconScanner::IconScanner(QObject *parent) : QObject(parent) {}
QStringList IconScanner::extraBases()
{
    QStringList bases;
    bases << QStringLiteral("/usr/share/pixmaps")
        << QDir::home().filePath(QStringLiteral(".local/share/pixmaps"));
    // Aggiungi i themeSearchPaths che NON sono basi di temi
    // (altrimenti scannerizziamo due volte tutto /usr/share/icons).
    const QStringList themeBases = ThemeRegistry::searchBases();
    for (const QString &p : QIcon::themeSearchPaths())
    {
        if (themeBases.contains(p))
            continue;
        if (!bases.contains(p))
            bases << p;
    }
    bases.removeDuplicates();
    return bases;
}
/*
QStringList IconScanner::extraBases()
{
    QStringList bases;
    bases << QStringLiteral("/usr/share/pixmaps")
    << QDir::home().filePath(QStringLiteral(".local/share/pixmaps"));
    for (const QString &p : QIcon::themeSearchPaths()) {
        if (!bases.contains(p))
            bases << p;
    }
    bases.removeDuplicates();
    return bases;
}
*/
QList<IconEntry> IconScanner::scan(const ThemeRegistry &registry,
                                   const QStringList &themes)
{
    QHash<QString, IconEntry> acc;

    const QList<ThemeInfo> &all = registry.themes();
    QStringList toScan = themes;
    if (toScan.isEmpty()) {
        for (const ThemeInfo &t : all)
            toScan << t.name;
    }

    qDebug() << "IconScanner::scan: themes to scan =" << toScan;

    for (const ThemeInfo &t : all) {
        if (!toScan.contains(t.name))
            continue;

        // qDebug() << "  theme" << t.name
        //          << "hasIndex=" << t.hasIndex
        //          << "sections=" << t.index.sections.size()
        //          << "absPath=" << t.absolutePath;

        if (t.hasIndex) {
            for (const ThemeSection &s : t.index.sections) {
                // qDebug() << "    section" << s.name
                //          << "dirs=" << s.directories.size()
                //          << "details=" << s.details.size();
                for (const ThemeDirectory &d : s.details) {
                    const QString dirPath =
                        t.absolutePath + QLatin1Char('/') + d.relativePath;
                    scanDirectory(dirPath, t.name, s.name, d.context,
                                  d.size, d.scale, true, acc);
                }
            }
        } else {
            // qDebug() << "    (no index) scanDir" << t.absolutePath;
            scanDirectory(t.absolutePath, t.name,
                          QStringLiteral("sparse"), QString(), 0, 1, false, acc);        }
    }

    for (const QString &base : extraBases()) {
        const QDir d(base);
        if (!d.exists())
            continue;
        // qDebug() << "  extraBase" << base;
        scanDirectory(base, QStringLiteral("_sparse_"),
                      QStringLiteral("sparse"), QString(), 0, 1, false, acc);
    }

    qDebug() << "IconScanner::scan: total entries =" << acc.size();
    QList<IconEntry> result = acc.values();
    std::sort(result.begin(), result.end(),
              [](const IconEntry &a, const IconEntry &b) {
                  // Ordina per nome (case-insensitive), poi per categoria,
                  // poi per tema, poi per path per stabilità.
                  const int cmpName = a.name.compare(b.name, Qt::CaseInsensitive);
                  if (cmpName != 0) return cmpName < 0;
                  if (a.category != b.category) return a.category < b.category;
                  if (a.theme != b.theme) return a.theme < b.theme;
                  return a.absolutePath < b.absolutePath;
              });
    return result;
}

void IconScanner::scanDirectory(const QString &absoluteDir,
                                const QString &theme,
                                const QString &category,
                                const QString &context,
                                int size,
                                int scale,
                                bool indexed,
                                QHash<QString, IconEntry> &acc)
{
    QDirIterator it(absoluteDir, kFilters, QDir::Files,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const QFileInfo fi = it.fileInfo();
        const QString name = fi.completeBaseName();
        const QString ext = fi.suffix().toLower();
        const QString key = theme + QLatin1Char('/') + name;

        auto itAcc = acc.find(key);
        if (itAcc == acc.end()) {
            IconEntry e;
            e.name = name;
            e.category = category;
            e.context = context;
            e.theme = theme;
            e.relativePath =
                QDir(absoluteDir).relativeFilePath(fi.absoluteFilePath());
            e.absolutePath = fi.absoluteFilePath();
            e.extension = ext;
            e.scalable = (ext == QStringLiteral("svg")
                          || ext == QStringLiteral("svgz"));
            e.symbolic = name.endsWith(QStringLiteral("-symbolic"));
            e.indexed = indexed;
            e.formats.insert(ext);
            if (e.scalable)
                e.sizes.append(0);          // 0 = scalable
            else if (size > 0)
                e.sizes.append(size * scale);
            e.allPaths.append(fi.absoluteFilePath());
            itAcc = acc.insert(key, e);
        } else {
            itAcc->formats.insert(ext);
            itAcc->scalable = itAcc->scalable
                              || (ext == QStringLiteral("svg")
                                  || ext == QStringLiteral("svgz"));
            if (!itAcc->allPaths.contains(fi.absoluteFilePath()))
                itAcc->allPaths.append(fi.absoluteFilePath());
            if (itAcc->scalable) {
                if (!itAcc->sizes.contains(0))
                    itAcc->sizes.append(0);
            } else if (size > 0) {
                const int px = size * scale;
                if (!itAcc->sizes.contains(px))
                    itAcc->sizes.append(px);
            }
        }
    }
}
} // namespace qib
