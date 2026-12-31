#include "Settings.h"

#include <QSettings>

namespace qib {

namespace {

// Chiavi QSettings. Raggruppate per area, nomi stabili.
// constexpr QLatin1StringView: Qt 6.7+ garantisce costruttore constexpr.
// Se un giorno servisse una migrazione, questo è l'unico punto da toccare.
namespace Keys {
constexpr QLatin1StringView kStartupTheme   ("General/startupTheme");
constexpr QLatin1StringView kIconSize       ("General/iconSize");
constexpr QLatin1StringView kScanMode       ("Scanner/scanMode");
constexpr QLatin1StringView kColorScheme    ("Ui/colorScheme");
constexpr QLatin1StringView kMultiTheme     ("MultiTheme/enabled");
constexpr QLatin1StringView kCompareThemes  ("MultiTheme/themes");
constexpr QLatin1StringView kUseCache       ("Cache/enabled");
constexpr QLatin1StringView kWindowGeometry ("Ui/windowGeometry");
constexpr QLatin1StringView kSplitterState  ("Ui/splitterState");
} // namespace Keys

// Helper: lettura tipizzata con default, evita il boilerplate
// value(key).toInt() / .toBool() / .toString() sparso.
template <typename T>
T read(const QSettings &s, QLatin1StringView key,
       const T &defaultValue = T{})
{
    const QVariant v = s.value(key, QVariant(defaultValue));
    return v.value<T>();
}
} // namespace

Settings &Settings::instance()
{
    static Settings s;
    return s;
}

Settings::Settings()
    : m_qsettings(QStringLiteral("qiconbrowser"),
                  QStringLiteral("qiconbrowser"))
{
}

QString Settings::startupTheme() const
{
    return read<QString>(m_qsettings, Keys::kStartupTheme);
}

void Settings::setStartupTheme(const QString &theme)
{
    m_qsettings.setValue(Keys::kStartupTheme, theme);
    emit changed();
}

int Settings::iconSize() const
{
    return read<int>(m_qsettings, Keys::kIconSize, 48);
}

void Settings::setIconSize(int size)
{
    m_qsettings.setValue(Keys::kIconSize, size);
    emit changed();
}

Settings::ScanMode Settings::scanMode() const
{
    const int v = read<int>(m_qsettings, Keys::kScanMode, 0);
    return static_cast<ScanMode>(v);
}

void Settings::setScanMode(ScanMode mode)
{
    m_qsettings.setValue(Keys::kScanMode, static_cast<int>(mode));
    emit changed();
}

Settings::ColorScheme Settings::colorScheme() const
{
    const int v = read<int>(m_qsettings, Keys::kColorScheme, 0);
    return static_cast<ColorScheme>(v);
}

void Settings::setColorScheme(ColorScheme cs)
{
    m_qsettings.setValue(Keys::kColorScheme, static_cast<int>(cs));
    emit changed();
}

bool Settings::multiTheme() const
{
    return read<bool>(m_qsettings, Keys::kMultiTheme, false);
}

void Settings::setMultiTheme(bool on)
{
    m_qsettings.setValue(Keys::kMultiTheme, on);
    emit changed();
}

QStringList Settings::compareThemes() const
{
    return read<QStringList>(m_qsettings, Keys::kCompareThemes);
}

void Settings::setCompareThemes(const QStringList &themes)
{
    m_qsettings.setValue(Keys::kCompareThemes, themes);
    emit changed();
}

bool Settings::useCache() const
{
    return read<bool>(m_qsettings, Keys::kUseCache, true);
}

void Settings::setUseCache(bool on)
{
    m_qsettings.setValue(Keys::kUseCache, on);
    emit changed();
}

QByteArray Settings::windowGeometry() const
{
    return read<QByteArray>(m_qsettings, Keys::kWindowGeometry);
}

void Settings::setWindowGeometry(const QByteArray &geo)
{
    m_qsettings.setValue(Keys::kWindowGeometry, geo);
    // Non emette changed(): è solo geometria, non una preferenza utente.
}

QByteArray Settings::splitterState() const
{
    return read<QByteArray>(m_qsettings, Keys::kSplitterState);
}

void Settings::setSplitterState(const QByteArray &state)
{
    m_qsettings.setValue(Keys::kSplitterState, state);
    // Non emette changed(): è solo stato UI.
}

} // namespace qib