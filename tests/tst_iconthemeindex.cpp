#include "core/IconThemeIndex.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace qib;

class TestIconThemeIndex : public QObject
{
    Q_OBJECT
private slots:
    void testMissingFile();
    void testMinimalTheme();
    void testSectionsAndDetails();
    void testInheritsParsing();
};

// Helper: scrive un file di test e ritorna true se ok.
// Usa un out-param per il path, così possiamo usare QVERIFY
// (che fa return senza valore) dentro la funzione.
static bool writeFile(const QTemporaryDir &dir, const QString &name,
    const QByteArray &content, QString *outPath)
{
    const QString path = dir.filePath(name);
    if (!QDir().mkpath(QFileInfo(path).absolutePath()))
        return false;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    if (f.write(content) != content.size())
        return false;
    f.close();
    if (outPath)
        *outPath = path;
    return true;
}

void TestIconThemeIndex::testMissingFile()
{
    const IconThemeIndex idx =
        parseIndexTheme(QStringLiteral("/nonexistent/index.theme"));
    QVERIFY(!idx.isValid());
    QVERIFY(idx.sections.isEmpty());
}

void TestIconThemeIndex::testMinimalTheme()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QString path;
    QVERIFY(writeFile(dir, QStringLiteral("index.theme"),
        QByteArray(
            "[Icon Theme]\n"
            "Name=Test Theme\n"
            "Comment=A test\n"
            "Inherits=hicolor, Adwaita\n"
            "Example=test\n"
            "\n"
            "[actions]\n"
            "Directories=actions/16,actions/24\n"
            "\n"
            "[actions/16]\n"
            "Size=16\n"
            "Type=Fixed\n"
            "Context=Actions\n"
            "\n"
            "[actions/24]\n"
            "Size=24\n"
            "Type=Fixed\n"
            "Context=Actions\n"),
        &path));
    const IconThemeIndex idx = parseIndexTheme(path);
    QFile check(path);
    QVERIFY(check.open(QIODevice::ReadOnly));
    const QByteArray content = check.readAll();
    check.close();
    QVERIFY(idx.isValid());
    QCOMPARE(idx.themeName, QStringLiteral("Test Theme"));
    QCOMPARE(idx.comment, QStringLiteral("A test"));
    QCOMPARE(idx.inherits, (QStringList{QStringLiteral("hicolor"),
        QStringLiteral("Adwaita")}));
    QCOMPARE(idx.sections.size(), 1);
    QCOMPARE(idx.sections.first().name, QStringLiteral("actions"));
    QCOMPARE(idx.sections.first().directories,
        (QStringList{QStringLiteral("actions/16"),
        QStringLiteral("actions/24")}));
    QCOMPARE(idx.sections.first().details.size(), 2);
    const ThemeDirectory d16 = idx.sections.first().details.at(0);
    QCOMPARE(d16.size, 16);
    QCOMPARE(d16.type, QStringLiteral("Fixed"));
    QCOMPARE(d16.context, QStringLiteral("Actions"));
    QCOMPARE(idx.allDirectories(),
        (QStringList{QStringLiteral("actions/16"),
        QStringLiteral("actions/24")}));
    QCOMPARE(idx.sectionForDirectory(QStringLiteral("actions/24")),
        QStringLiteral("actions"));
    QCOMPARE(idx.directoryDetails(QStringLiteral("actions/24")).size, 24);
}

void TestIconThemeIndex::testSectionsAndDetails()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QString path;
    QVERIFY(writeFile(dir, QStringLiteral("index.theme"),
        QByteArray(
            "[Icon Theme]\n"
            "Name=Multi\n"
            "\n"
            "[apps]\n"
            "Directories=apps/48\n"
            "\n"
            "[apps/48]\n"
            "Size=48\n"
            "Type=Threshold\n"
            "Threshold=4\n"
            "Context=Applications\n"
            "\n"
            "[mimetypes]\n"
            "Directories=mimetypes/scalable\n"
            "\n"
            "[mimetypes/scalable]\n"
            "Size=0\n"
            "Type=Scalable\n"
            "Context=MimeTypes\n"
            "MinSize=8\n"
            "MaxSize=512\n"),
        &path));
    const IconThemeIndex idx = parseIndexTheme(path);
    QFile check(path);
    QVERIFY(check.open(QIODevice::ReadOnly));
    const QByteArray content = check.readAll();
    check.close();
    QCOMPARE(idx.sections.size(), 2);
    const ThemeSection *apps = nullptr;
    const ThemeSection *mimes = nullptr;
    for (const ThemeSection &s : idx.sections)
    {
        if (s.name == QStringLiteral("apps")) apps = &s;
        if (s.name == QStringLiteral("mimetypes")) mimes = &s;
    }
    QVERIFY(apps);
    QVERIFY(mimes);
    QCOMPARE(apps->details.first().type, QStringLiteral("Threshold"));
    QCOMPARE(apps->details.first().threshold, 4);
    QCOMPARE(mimes->details.first().type, QStringLiteral("Scalable"));
    QCOMPARE(mimes->details.first().size, 0);
    QCOMPARE(mimes->details.first().context, QStringLiteral("MimeTypes"));
}

void TestIconThemeIndex::testInheritsParsing()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QString path;
    QVERIFY(writeFile(dir, QStringLiteral("index.theme"),
        QByteArray(
            "[Icon Theme]\n"
            "Name=X\n"
            "Inherits=  hicolor ,  Adwaita ,  breeze  \n"),
        &path));
    const IconThemeIndex idx = parseIndexTheme(path);
    QFile check(path);
    QVERIFY(check.open(QIODevice::ReadOnly));
    const QByteArray content = check.readAll();
    check.close();
    QCOMPARE(idx.inherits, (QStringList{QStringLiteral("hicolor"),
        QStringLiteral("Adwaita"),
        QStringLiteral("breeze")}));
}

QTEST_MAIN(TestIconThemeIndex)
#include "tst_iconthemeindex.moc"