#pragma once

#include "IconThemeIndex.h"

#include <QList>
#include <QString>
#include <QStringList>

namespace qib {

struct ThemeInfo {
    QString name;           // nome directory (= nome tema per QIcon::setThemeName)
    QString absolutePath;   // directory del tema (contiene index.theme)
    IconThemeIndex index;   // contenuto di index.theme
    bool hasIndex = false;  // true se index.theme esiste ed è valido
};

class ThemeRegistry
{
public:
    ThemeRegistry();

    // Scansiona le basi note e ritorna l'elenco dei temi trovati.
    // Un tema è "valido" se ha un index.theme con [Icon Theme].
    // Ordina per nome.
    void scan();

    // Elenco dei temi scansionati (ordinato per nome).
    const QList<ThemeInfo> &themes() const { return m_themes; }

    // Cerca un tema per nome (directory). Ritorna nullptr se assente.
    const ThemeInfo *find(const QString &name) const;

    // Basi di ricerca usate (per debug/UI).
    static QStringList searchBases();

    // Restituisce il tema corrente di sistema (QIcon::themeName()), se
    // presente tra quelli scansionati; altrimenti il primo tema "hicolor"
    // o il primo disponibile; altrimenti QString().
    QString defaultThemeName() const;

private:
    QList<ThemeInfo> m_themes;
};

} // namespace qib