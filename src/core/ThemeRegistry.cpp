#include "ThemeRegistry.h"

#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QStandardPaths>

namespace qib {

QStringList ThemeRegistry::searchBases()
{
    // Ordine: system dirs, poi user dirs. QIcon::themeSearchPaths()
    // include già /usr/share/icons e ~/.local/share/icons, ma aggiungiamo
    // esplicitamente le basi canoniche per non dipendere da Qt.
    QStringList bases;
    bases << QStringLiteral("/usr/share/icons")
          << QStringLiteral("/usr/local/share/icons")
          << QDir::home().filePath(QStringLiteral(".local/share/icons"))
          << QDir::home().filePath(QStringLiteral(".icons"));

    // Aggiungiamo anche ciò che Qt considera search path, per coerenza
    // con QIcon::fromTheme().
    for (const QString &p : QIcon::themeSearchPaths()) {
        if (!bases.contains(p))
            bases << p;
    }

    bases.removeDuplicates();
    return bases;
}

ThemeRegistry::ThemeRegistry() = default;

void ThemeRegistry::scan()
{
    m_themes.clear();
    const QStringList bases = searchBases();

    for (const QString &base : bases) {
        const QDir dir(base);
        if (!dir.exists())
            continue;

        const QFileInfoList entries =
            dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);

        for (const QFileInfo &fi : entries) {
            const QString themeDir = fi.absoluteFilePath();
            const QString indexFile = themeDir + QStringLiteral("/index.theme");

            ThemeInfo info;
            info.name = fi.fileName();
            info.absolutePath = themeDir;

            if (QFileInfo::exists(indexFile)) {
                info.index = parseIndexTheme(indexFile);
                info.hasIndex = info.index.isValid();
            }

            // Un tema senza index.theme valido non è utilizzabile da
            // QIcon::setThemeName() in modo affidabile: lo includiamo
            // comunque (potrebbe essere un tema "nudo" usato da app che
            // passano path espliciti), ma marcato hasIndex=false.
            // Per evitare duplicati tra basi diverse (stesso nome tema in
            // /usr e ~/.local), teniamo la prima occorrenza.
            bool duplicate = false;
            for (const ThemeInfo &existing : m_themes) {
                if (existing.name == info.name) {
                    duplicate = true;
                    break;
                }
            }
            if (!duplicate)
                m_themes.append(info);
        }
    }

    std::sort(m_themes.begin(), m_themes.end(),
              [](const ThemeInfo &a, const ThemeInfo &b) {
                  return a.name.localeAwareCompare(b.name) < 0;
              });
}

const ThemeInfo *ThemeRegistry::find(const QString &name) const
{
    for (const ThemeInfo &t : m_themes) {
        if (t.name == name)
            return &t;
    }
    return nullptr;
}

QString ThemeRegistry::defaultThemeName() const
{
    const QString current = QIcon::themeName();
    if (!current.isEmpty() && find(current))
        return current;

    if (find(QStringLiteral("hicolor")))
        return QStringLiteral("hicolor");

    if (!m_themes.isEmpty())
        return m_themes.first().name;

    return {};
}

} // namespace qib