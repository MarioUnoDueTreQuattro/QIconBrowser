#include "IconThemeIndex.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QTextStream>

namespace qib
{

static QStringList splitCommaList(const QString &value)
{
    QStringList out;
    const auto parts = value.split(QLatin1Char(','), Qt::SkipEmptyParts);
    out.reserve(parts.size());
    for (const QString &p : parts)
    {
        const QString t = p.trimmed();
        if (!t.isEmpty())
            out << t;
    }
    return out;
}

QStringList IconThemeIndex::allDirectories() const
{
    QStringList out;
    for (const ThemeSection &s : sections)
        out << s.directories;
    out.removeDuplicates();
    return out;
}

QString IconThemeIndex::sectionForDirectory(const QString &relativeDir) const
{
    for (const ThemeSection &s : sections)
    {
        if (s.directories.contains(relativeDir))
            return s.name;
    }
    return {};
}

ThemeDirectory IconThemeIndex::directoryDetails(const QString &relativeDir) const
{
    for (const ThemeSection &s : sections)
    {
        for (const ThemeDirectory &d : s.details)
        {
            if (d.relativePath == relativeDir)
                return d;
        }
    }
    return {};
}

// --- parser INI minimale, specifico per index.theme ---
//
// Formato:
// # commento
// [Sezione]
// Chiave=Valore
//
// Le sezioni possono contenere '/' (es. [actions/16]).
// I valori possono avere spazi attorno a '=' e dopo ','.
// Le righe vuote vengono ignorate.
//
// Ritorna una mappa sezione -> (chiave -> valore).
static QHash<QString, QHash<QString, QString>>
parseIni(const QString &path)
{
    QHash<QString, QHash<QString, QString>> result;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        // qDebug() << "parseIni: cannot open" << path;
        return result;
    }
    QTextStream ts(&f);
    QString currentSection;
    int lineNo = 0;
    while (!ts.atEnd())
    {
        QString line = ts.readLine();
        ++lineNo;
        // qDebug() << "parseIni line" << lineNo << ":" << line;
        // Trim e rimozione commenti inline (#). Attenzione: '#' dentro
        // un valore (raro in index.theme) verrebbe tagliato; accettabile.
        const int hashPos = line.indexOf(QLatin1Char('#'));
        if (hashPos >= 0)
            line.truncate(hashPos);
        line = line.trimmed();
        if (line.isEmpty())
            continue;
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']')))
        {
            currentSection = line.mid(1, line.size() - 2).trimmed();
            if (!result.contains(currentSection))
                result.insert(currentSection, {});
            continue;
        }
        const int eq = line.indexOf(QLatin1Char('='));
        if (eq < 0 || currentSection.isEmpty())
            continue;
        const QString key = line.left(eq).trimmed();
        const QString value = line.mid(eq + 1).trimmed();
        if (!key.isEmpty())
            result[currentSection].insert(key, value);
    }
    // qDebug() << "parseIni: sections found:" << result.keys();
    return result;
}

IconThemeIndex parseIndexTheme(const QString &indexThemePath)
{
    IconThemeIndex result;
    result.absolutePath = indexThemePath;
    QFileInfo fi(indexThemePath);
    // qDebug() << "parseIndexTheme:" << indexThemePath
    // << "exists=" << fi.exists()
    // << "isFile=" << fi.isFile();
    if (!fi.exists() || !fi.isFile())
        return result;
    const auto ini = parseIni(indexThemePath);
    // --- metadati del tema dalla sezione [Icon Theme] ---
    const auto iconThemeIt = ini.constFind(QStringLiteral("Icon Theme"));
    if (iconThemeIt != ini.constEnd())
    {
        const auto &m = *iconThemeIt;
        result.themeName = m.value(QStringLiteral("Name"));
        result.comment = m.value(QStringLiteral("Comment"));
        result.inherits = splitCommaList(m.value(QStringLiteral("Inherits")));
        result.example = splitCommaList(m.value(QStringLiteral("Example")));
        result.hidden = m.value(QStringLiteral("Hidden"));
    }
    // --- sezioni di icone ---
    // Formato freedesktop standard:
    //   [Icon Theme]
    //   Directories=actions/16,actions/22,apps/16,...
    //
    //   [actions/16]
    //   Size=16
    //   Type=Fixed
    //   Context=Actions
    //
    // La categoria è il primo componente del path ("actions/16" → "actions").
    // Il Context viene dalla sezione [dir].
    //
    // Alcuni temi (es. quelli KDE più vecchi) possono avere anche sezioni
    // padre [actions] con Directories= proprio; le supportiamo comunque.

    // Raccogli tutte le directory dichiarate: prima da [Icon Theme],
    // poi da eventuali sezioni padre [categoria].
    QStringList allDirs;
    if (iconThemeIt != ini.constEnd()) {
        allDirs << splitCommaList(
            iconThemeIt->value(QStringLiteral("Directories")));
    }
    for (auto it = ini.constBegin(); it != ini.constEnd(); ++it) {
        const QString &sectionName = it.key();
        if (sectionName == QStringLiteral("Icon Theme"))
            continue;
        const QStringList dirs = splitCommaList(
            it->value(QStringLiteral("Directories")));
        for (const QString &d : dirs) {
            if (!allDirs.contains(d))
                allDirs << d;
        }
    }
    allDirs.removeDuplicates();

    // Raggruppa per categoria (primo componente del path).
    QHash<QString, ThemeSection> sectionsByCategory;

    for (const QString &dir : allDirs) {
        const int slash = dir.indexOf(QLatin1Char('/'));
        const QString category = (slash > 0) ? dir.left(slash)
                                             : QStringLiteral("other");

        // Crea (o recupera) la sezione per questa categoria.
        auto catIt = sectionsByCategory.find(category);
        if (catIt == sectionsByCategory.end()) {
            ThemeSection s;
            s.name = category;
            sectionsByCategory.insert(category, s);
            catIt = sectionsByCategory.find(category);
        }

        ThemeDirectory td;
        td.relativePath = dir;

        // Dettagli dalla sezione [dir].
        const auto detailIt = ini.constFind(dir);
        if (detailIt != ini.constEnd()) {
            const auto &dm = *detailIt;
            td.size      = dm.value(QStringLiteral("Size")).toInt();
            td.type      = dm.value(QStringLiteral("Type"));
            td.context   = dm.value(QStringLiteral("Context"));
            td.threshold = dm.value(QStringLiteral("Threshold"),
                                    QStringLiteral("2")).toInt();
            td.scale     = dm.value(QStringLiteral("Scale"),
                                QStringLiteral("1")).toInt();
        }
        if (td.type.isEmpty())
            td.type = (td.size == 0) ? QStringLiteral("Scalable")
                                     : QStringLiteral("Fixed");

        catIt->directories.append(dir);
        catIt->details.append(td);
    }

    // Ordina le sezioni per nome.
    QList<ThemeSection> sortedSections;
    sortedSections.reserve(sectionsByCategory.size());
    for (auto it = sectionsByCategory.constBegin();
         it != sectionsByCategory.constEnd(); ++it) {
        sortedSections.append(it.value());
    }
    std::sort(sortedSections.begin(), sortedSections.end(),
              [](const ThemeSection &a, const ThemeSection &b) {
                  return a.name < b.name;
              });

    result.sections = sortedSections;

    return result;
    // Ordina le sezioni per nome (output stabile)
    std::sort(result.sections.begin(), result.sections.end(),
        [](const ThemeSection & a, const ThemeSection & b)
    {
        return a.name < b.name;
    });
    return result;
}
} // namespace qib