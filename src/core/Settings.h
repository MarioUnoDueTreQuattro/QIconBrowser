// Settings.h
#pragma once

#include <QObject>
#include <QSettings>
#include <QString>
#include <QStringList>

namespace qib {

class Settings : public QObject
{
    Q_OBJECT
public:
    static Settings &instance();

    // Tema all'avvio: vuoto = segui sistema
    QString startupTheme() const;
    void setStartupTheme(const QString &theme);

    // Dimensione anteprima griglia
    int iconSize() const;
    void setIconSize(int size);

    // Modalità scansione
    enum class ScanMode { ThemeOnly, AllFilesystem };
    ScanMode scanMode() const;
    void setScanMode(ScanMode mode);

    // Colore UI
    enum class ColorScheme { System, Light, Dark };
    ColorScheme colorScheme() const;
    void setColorScheme(ColorScheme cs);

    // Confronto multi-tema
    bool multiTheme() const;
    void setMultiTheme(bool on);
    QStringList compareThemes() const;
    void setCompareThemes(const QStringList &themes);

    // Cache
    bool useCache() const;
    void setUseCache(bool on);

    // Geometria finestra e stato splitter (non emettono changed)
    QByteArray windowGeometry() const;
    void setWindowGeometry(const QByteArray &geo);
    QByteArray splitterState() const;
    void setSplitterState(const QByteArray &state);
signals:
    void changed();

private:
    Settings();
    mutable QSettings m_qsettings;
};

} // namespace qib