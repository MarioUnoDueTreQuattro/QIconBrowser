#include "MainWindow.h"
#include "SettingsDialog.h"
#include "ui_MainWindow.h"

#include "ui/IconDelegate.h"
#include "core/IconScanner.h"
#include "core/ThemeRegistry.h"
#include "model/CategoryModel.h"
#include "model/IconFilterProxy.h"
#include "model/IconModel.h"
#include "model/IconRoles.h"

#include <QApplication>
#include <QClipboard>
#include <QDebug>
#include <QScrollBar>
#include <QThread>
#include <QTreeView>
#include <QMenu>
#include <QDesktopServices>
#include <QUrl>
#include <QFileInfo>
#include <QMenuBar>
#include <QStyleHints>
#include <core/IconCache.h>
#include <core/Settings.h>

namespace qib
{

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    auto *settingsAction = new QAction(tr("Settings..."), this);
    settingsAction->setShortcut(QKeySequence::Preferences);
    addAction(settingsAction); // per il menu contestuale / shortcut
    connect(settingsAction, &QAction::triggered,
            this, &MainWindow::onSettings);
    auto *menuBar = new QMenuBar(this);
    setMenuBar(menuBar);
    auto *fileMenu = menuBar->addMenu(tr("&File"));
    fileMenu->addAction(settingsAction);
    fileMenu->addSeparator();
    auto *quitAction = fileMenu->addAction(tr("&Quit"));
    connect(quitAction, &QAction::triggered, this, &QWidget::close);
    m_model = new IconModel(this);
    m_categoryModel = new CategoryModel(this);
    m_proxy = new IconFilterProxy(this);
    m_proxy->setSourceModel(m_model);
    ui->iconView->setModel(m_proxy);
    ui->iconView->setViewMode(QListView::IconMode);
    ui->iconView->setResizeMode(QListView::Adjust);
    ui->iconView->setUniformItemSizes(true);
    ui->iconView->setWordWrap(true);
    ui->iconView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->iconView->setIconSize({48, 48});
    ui->iconView->setGridSize({48 * 2 + 48, 48 + 56});
    ui->iconView->setItemDelegate(new IconDelegate(this));
    ui->iconView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->iconView, &QListView::customContextMenuRequested,
        this, &MainWindow::onIconContextMenu);
    ui->iconView->setDragEnabled(true);
    ui->iconView->setDragDropMode(QAbstractItemView::DragOnly);
    ui->categoryView->setModel(m_categoryModel);
    ui->categoryView->setHeaderHidden(true);
    connect(ui->themeCombo, &QComboBox::currentTextChanged,
        this, &MainWindow::onThemeChanged);
    connect(ui->searchEdit, &QLineEdit::textChanged,
        this, &MainWindow::onSearchChanged);
    connect(ui->sizeSpin, qOverload<int>(&QSpinBox::valueChanged),
        this, &MainWindow::onSizeChanged);
    connect(ui->categoryView->selectionModel(),
        &QItemSelectionModel::currentChanged,
        this, [this](const QModelIndex & cur, const QModelIndex &)
    {
        onCategorySelected(cur);
    });
    connect(ui->iconView->selectionModel(),
        &QItemSelectionModel::currentChanged,
        this, [this](const QModelIndex & cur, const QModelIndex &)
    {
        onIconSelected(cur);
    });
    connect(ui->iconView, &QListView::doubleClicked,
        this, &MainWindow::onIconDoubleClicked);
    connect(ui->copyNameButton, &QPushButton::clicked,
        this, &MainWindow::onCopyName);
    connect(ui->copyFromThemeButton, &QPushButton::clicked,
        this, &MainWindow::onCopyFromTheme);
    connect(ui->copyPathButton, &QPushButton::clicked,
        this, &MainWindow::onCopyPath);
}

MainWindow::~MainWindow()
{
    if (m_scanThread)
    {
        m_scanThread->quit();
        m_scanThread->wait();
    }
    delete ui;
}

void MainWindow::setThemeRegistry(ThemeRegistry *reg)
{
    m_registry = reg;
    if (!m_registry)
        return;
    ui->themeCombo->blockSignals(true);
    ui->themeCombo->clear();
    for (const ThemeInfo &t : m_registry->themes())
        ui->themeCombo->addItem(t.name);
    const QString def = m_registry->defaultThemeName();
    const int idx = ui->themeCombo->findText(def);
    if (idx >= 0)
        ui->themeCombo->setCurrentIndex(idx);
    ui->themeCombo->blockSignals(false);
    rebuildModel(ui->themeCombo->currentText());
}

void MainWindow::onIconContextMenu(const QPoint &pos)
{
    const QModelIndex idx = ui->iconView->indexAt(pos);
    if (!idx.isValid())
        return;
    const QModelIndex srcIdx = m_proxy->mapToSource(idx);
    const QString name = m_model->data(srcIdx, NameRole).toString();
    const QString absPath = m_model->data(srcIdx, AbsolutePathRole).toString();
    const QString relPath = m_model->data(srcIdx, RelativePathRole).toString();
    const QString ext = m_model->data(srcIdx, ExtensionRole).toString();
    const QString nameWithExt = ext.isEmpty()
        ? name : name + QLatin1Char('.') + ext;
    QMenu menu(this);
    menu.addAction(QStringLiteral("Copia nome"), this, [name]()
    {
        QApplication::clipboard()->setText(name);
    });
    menu.addAction(QStringLiteral("Copia nome con estensione"), this,
        [nameWithExt]()
    {
        QApplication::clipboard()->setText(nameWithExt);
    });
    menu.addAction(QStringLiteral("Copia QIcon::fromTheme(\"%1\")").arg(name),
        this, [name]()
    {
        QApplication::clipboard()->setText(
            QStringLiteral("QIcon::fromTheme(\"%1\")").arg(name));
    });
    menu.addSeparator();
    menu.addAction(QStringLiteral("Copia path completo"), this, [absPath]()
    {
        QApplication::clipboard()->setText(absPath);
    });
    menu.addAction(QStringLiteral("Copia directory"), this, [absPath]()
    {
        QApplication::clipboard()->setText(QFileInfo(absPath).absolutePath());
    });
    menu.addAction(QStringLiteral("Copia path relativo al tema"), this,
        [relPath]()
    {
        QApplication::clipboard()->setText(relPath);
    });
    menu.addSeparator();
    menu.addAction(QStringLiteral("Apri directory nel file manager"), this,
        [absPath]()
    {
        QDesktopServices::openUrl(
            QUrl::fromLocalFile(QFileInfo(absPath).absolutePath()));
    });
    menu.exec(ui->iconView->viewport()->mapToGlobal(pos));
}

void MainWindow::rebuildModel(const QString &theme)
{
    if (!m_registry)
        return;
    QList<IconEntry> entries;
    if (IconCache::load(theme, entries))
    {
        m_model->setEntries(entries);
        m_categoryModel->buildFromEntries(entries);
        updateCount();
        return;
    }
    // Evita scansioni concorrenti
    if (m_scanThread)
    {
        m_scanThread->quit();
        m_scanThread->wait();
        m_scanThread->deleteLater();
        m_scanThread = nullptr;
    }
    auto *scanner = new IconScanner;
    m_scanThread = new QThread(this);
    scanner->moveToThread(m_scanThread);
    connect(m_scanThread, &QThread::started, scanner, [this, scanner, theme]()
    {
        const QList<IconEntry> entries = scanner->scan(*m_registry, {theme});
        emit scanFinished(entries);
        scanner->deleteLater();
    });
    connect(scanner, &IconScanner::progress, this,
        [this](int done, int total, const QString & path)
    {
        ui->countLabel->setText(tr("Scanning %1/%2: %3")
            .arg(done).arg(total).arg(path));
    });
    connect(this, &MainWindow::scanFinished, this,
        [this](const QList<IconEntry> &entries)
    {
        m_model->setEntries(entries);
        m_categoryModel->buildFromEntries(entries);
        updateCount();
        if (m_scanThread)
        {
            m_scanThread->quit();
            m_scanThread->wait();
            m_scanThread->deleteLater();
            m_scanThread = nullptr;
        }
    });
    m_scanThread->start();
}

void MainWindow::onThemeChanged(const QString &theme)
{
    QIcon::setThemeName(theme);
    rebuildModel(theme);
}

void MainWindow::onSearchChanged(const QString &text)
{
    m_proxy->setFilterFixedString(text);
    updateCount();
}

void MainWindow::onSizeChanged(int size)
{
    ui->iconView->setIconSize({size, size});
    ui->iconView->setGridSize({size * 2 + 48, size + 56});
}

void MainWindow::onCategorySelected(const QModelIndex &idx)
{
    if (!idx.isValid())
    {
        m_proxy->setCategoryFilter({});
        return;
    }
    m_proxy->setCategoryFilter(m_categoryModel->categoryForIndex(idx));
    updateCount();
}

void MainWindow::onIconSelected(const QModelIndex &idx)
{
    if (!idx.isValid())
    {
        ui->detailPreview->clear();
        ui->detailName->clear();
        return;
    }
    const QModelIndex srcIdx = m_proxy->mapToSource(idx);
    const QString name = m_model->data(srcIdx, NameRole).toString();
    const QString absPath = m_model->data(srcIdx, AbsolutePathRole).toString();
    ui->detailName->setText(name);
    ui->detailCategory->setText(m_model->data(srcIdx, CategoryRole).toString());
    ui->detailContext->setText(m_model->data(srcIdx, ContextRole).toString());
    ui->detailFormats->setText(
        m_model->data(srcIdx, FormatsRole).toStringList().join(", "));
    ui->detailPath->setText(absPath);
    // ui->detailPreview->setPixmap(QIcon(absPath).pixmap(128, 128));
    const int row = m_model->data(srcIdx, EntryRole).toInt();
    if (row >= 0 && row < m_model->entries().size())
    {
        const IconEntry &e = m_model->entries().at(row);
        const QString previewPath = IconModel::bestPreviewPath(e);
        const QIcon icon(previewPath);
        // Pixmap a 128 con devicePixelRatio per HiDPI
        const QPixmap pm = icon.pixmap(QSize(128, 128) * devicePixelRatioF());
        QPixmap scaled = pm;
        scaled.setDevicePixelRatio(devicePixelRatioF());
        ui->detailPreview->setPixmap(scaled);
    }
    const QVariantList sizes = m_model->data(srcIdx, SizesRole).toList();
    QStringList sizeStrs;
    for (const QVariant &v : sizes)
    {
        const int s = v.toInt();
        if (s == 0)
            sizeStrs << QStringLiteral("scalable");
        else
            sizeStrs << QString::number(s);
    }
    ui->detailSizes->setText(sizeStrs.join(QStringLiteral(", ")));
}

void MainWindow::onIconDoubleClicked(const QModelIndex &idx)
{
    if (!idx.isValid())
        return;
    const QModelIndex srcIdx = m_proxy->mapToSource(idx);
    const QString name = m_model->data(srcIdx, NameRole).toString();
    QApplication::clipboard()->setText(name);
    ui->countLabel->setText(tr("Copied: %1").arg(name));
}

void MainWindow::onCopyName()
{
    const QModelIndex idx = ui->iconView->currentIndex();
    if (!idx.isValid()) return;
    const QModelIndex srcIdx = m_proxy->mapToSource(idx);
    QApplication::clipboard()->setText(
        m_model->data(srcIdx, NameRole).toString());
}

void MainWindow::onCopyFromTheme()
{
    const QModelIndex idx = ui->iconView->currentIndex();
    if (!idx.isValid()) return;
    const QModelIndex srcIdx = m_proxy->mapToSource(idx);
    const QString name = m_model->data(srcIdx, NameRole).toString();
    QApplication::clipboard()->setText(
        QStringLiteral("QIcon::fromTheme(\"%1\")").arg(name));
}

void MainWindow::onCopyPath()
{
    const QModelIndex idx = ui->iconView->currentIndex();
    if (!idx.isValid()) return;
    const QModelIndex srcIdx = m_proxy->mapToSource(idx);
    QApplication::clipboard()->setText(
        m_model->data(srcIdx, AbsolutePathRole).toString());
}

void MainWindow::updateCount()
{
    ui->countLabel->setText(tr("%1 icons").arg(m_proxy->rowCount()));
}

void MainWindow::onSettings()
{
    SettingsDialog dlg(m_registry, this);
    if (dlg.exec() == QDialog::Accepted) {
        applySettings();
    }
}

void MainWindow::applySettings()
{
    const Settings &s = Settings::instance();

    // Tema all'avvio (se vuoto, segui sistema)
    QString theme = s.startupTheme();
    if (theme.isEmpty())
        theme = m_registry->defaultThemeName();
    const int idx = ui->themeCombo->findText(theme);
    if (idx >= 0) {
        ui->themeCombo->blockSignals(true);
        ui->themeCombo->setCurrentIndex(idx);
        ui->themeCombo->blockSignals(false);
        onThemeChanged(theme);
    }

    // Dimensione
    ui->sizeSpin->setValue(s.iconSize());

    // Colore UI: Qt 6.8+ ha QStyleHints::setColorScheme
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    QStyleHints *hints = QGuiApplication::styleHints();
    switch (s.colorScheme()) {
    case Settings::ColorScheme::System:
        hints->setColorScheme(Qt::ColorScheme::Unknown); break;
    case Settings::ColorScheme::Light:
        hints->setColorScheme(Qt::ColorScheme::Light); break;
    case Settings::ColorScheme::Dark:
        hints->setColorScheme(Qt::ColorScheme::Dark); break;
    }
#endif

    // Multi-tema: in Fase 2C aggiungeremo la vista a colonne.
    // Per ora memorizziamo solo la preferenza.
}
} // namespace qib
