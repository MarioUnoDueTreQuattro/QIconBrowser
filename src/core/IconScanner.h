#pragma once

#include "IconEntry.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

namespace qib {

    class ThemeRegistry;

    class IconScanner : public QObject
    {
        Q_OBJECT
    public:
        explicit IconScanner(QObject *parent = nullptr);

        // Scansiona i temi indicati (vuoto = tutti) e ritorna le icone.
        // Emette progress() durante il lavoro.
        // Il chiamante può invocarlo in un thread separato.
        QList<IconEntry> scan(const ThemeRegistry &registry,
                              const QStringList &themes = {});

    signals:
        void progress(int done, int total, const QString &currentPath);

    private:
        // Basi aggiuntive oltre ai temi: pixmaps e themeSearchPaths.
        static QStringList extraBases();

        // Scansiona una directory ricorsivamente, producendo IconEntry.
        void scanDirectory(const QString &absoluteDir,
                           const QString &theme,
                           const QString &category,
                           const QString &context,
                           int size,
                           int scale,
                           bool indexed,
                           QHash<QString, IconEntry> &acc);
    };

} // namespace qib
