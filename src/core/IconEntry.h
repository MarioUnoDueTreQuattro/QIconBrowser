#pragma once

#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

namespace qib {

    // Una singola icona "logica": un nome può avere più file (taglie/formati
    // diversi) in directory diverse dello stesso tema.
    struct IconEntry {
        QString name;                 // "configure" (senza estensione)
        QString category;             // "actions", "apps", ... oppure "sparse"
        QString context;              // "Actions" (campo Context di index.theme)
        QString theme;                // "breeze-dark"
        QString relativePath;         // "actions/48/configure.svg"
        QString absolutePath;         // "/usr/share/icons/..."
        QString extension;            // "svg", "png", ...

        QList<int> sizes;             // {16, 22, 24, 32, 48} ; 0 = scalable
        QSet<QString> formats;        // {"png", "svg"}
        bool scalable = false;        // true se almeno un .svg/.svgz
        bool symbolic = false;        // true se nome termina con "-symbolic"
        bool indexed = true;          // false se in directory non indicizzata (sparse)

        // Tutti i path assoluti che rappresentano questa icona (stesso nome,
        // taglie/formati diversi). Il primo è quello "principale".
        QStringList allPaths;

        bool isValid() const { return !name.isEmpty() && !absolutePath.isEmpty(); }
    };

} // namespace qib
