#include "core/ThemeRegistry.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

using namespace qib;

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("qiconbrowser"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));
    app.setOrganizationName(QStringLiteral("qiconbrowser"));

    // Traduzione dell'app (qiconbrowser_it.qm) e delle stringhe Qt standard
    // (qtbase_it.qm) per i dialoghi standard (es. QFileDialog).
    QTranslator appTranslator;
    QTranslator qtTranslator;

    const QLocale locale = QLocale::system();
    const QString localeName = locale.name(); // es. "it_IT"

    // qiconbrowser_<lang>.qm: la generiamo con lupdate/lrelease.
    // Il file .qm è incorporato nelle risorse con prefisso /i18n/.
    if (appTranslator.load(QStringLiteral(":/i18n/qiconbrowser_%1.qm")
                               .arg(localeName))) {
        app.installTranslator(&appTranslator);
    } else if (appTranslator.load(QStringLiteral(":/i18n/qiconbrowser_%1.qm")
                                      .arg(localeName.left(2)))) {
        app.installTranslator(&appTranslator);
    }

    // Traduzione delle stringhe Qt (opzionale, per QFileDialog ecc.)
    const QString qtTrPath =
        QLibraryInfo::path(QLibraryInfo::TranslationsPath);
    if (qtTranslator.load(QStringLiteral("qtbase_%1").arg(localeName),
                          qtTrPath)) {
        app.installTranslator(&qtTranslator);
    } else if (qtTranslator.load(QStringLiteral("qtbase_%1")
                                     .arg(localeName.left(2)), qtTrPath)) {
        app.installTranslator(&qtTranslator);
    }

    ThemeRegistry reg;
    reg.scan();

    MainWindow win;
    win.setThemeRegistry(&reg);
    win.resize(1200, 700);
    win.setWindowTitle(QStringLiteral("QIconBrowser"));
    win.show();

    return app.exec();
}