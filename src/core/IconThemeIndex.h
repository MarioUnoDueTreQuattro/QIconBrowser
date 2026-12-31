#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace qib {

// Una directory dichiarata in index.theme, con i suoi attributi.
struct ThemeDirectory {
    QString relativePath;   // es. "actions/48"
    int     size     = 0;   // 0 = scalable
    QString type;           // "Fixed", "Scalable", "Threshold"
    int     threshold = 2;
    int     scale    = 1;
    QString context;        // es. "Actions"
};

// Una sezione di index.theme (es. [actions], [apps], ...).
// La sezione speciale "Icon Theme" contiene i metadati del tema.
struct ThemeSection {
    QString name;                  // "actions", "apps", ...
    QStringList directories;       // path relativi dichiarati in Directories=
    QList<ThemeDirectory> details; // dettagli risolti per ogni directory
};

// Rappresentazione completa di un index.theme.
struct IconThemeIndex {
    QString absolutePath;          // path di index.theme
    QString themeName;             // campo Name=
    QString comment;               // campo Comment=
    QStringList inherits;          // campo Inherits= (split per virgola)
    QStringList example;           // campo Example=
    QString hidden;                // campo Hidden= (stringa "true"/"false")

    // Sezioni per contesto (chiave = nome sezione, es. "actions").
    QList<ThemeSection> sections;

    // Tutte le directory dichiarate (relative) in tutte le sezioni.
    QStringList allDirectories() const;

    // Cerca la sezione che contiene una data directory relativa.
    // Ritorna QString() se non trovata.
    QString sectionForDirectory(const QString &relativeDir) const;

    // Trova i dettagli di una directory relativa.
    // Ritorna un ThemeDirectory "vuoto" (size=0) se non trovata.
    ThemeDirectory directoryDetails(const QString &relativeDir) const;

    bool isValid() const { return !themeName.isEmpty(); }
};

// Parser: legge un index.theme e ritorna la struttura.
// Non lancia eccezioni: se il file non esiste o è malformato,
// ritorna un IconThemeIndex con isValid()==false.
IconThemeIndex parseIndexTheme(const QString &indexThemePath);

} // namespace qib