#include "SettingsDialog.h"
#include "ui_SettingsDialog.h"

#include "core/IconCache.h"
#include "core/Settings.h"
#include "core/ThemeRegistry.h"

#include <QColor>
#include <QListWidgetItem>
#include <QPalette>
#include <QStyleHints>

namespace qib {

    SettingsDialog::SettingsDialog(ThemeRegistry *registry, QWidget *parent)
    : QDialog(parent), ui(new Ui::SettingsDialog), m_registry(registry)
    {
        ui->setupUi(this);

        // Popola combo tema
        ui->themeCombo->addItem(tr("Follow system"), QString());
        if (m_registry) {
            for (const ThemeInfo &t : m_registry->themes())
                ui->themeCombo->addItem(t.name, t.name);
        }

        // Carica valori correnti
        const Settings &s = Settings::instance();
        const int themeIdx = ui->themeCombo->findData(s.startupTheme());
        if (themeIdx >= 0) ui->themeCombo->setCurrentIndex(themeIdx);

        ui->iconSizeSpin->setValue(s.iconSize());
        ui->scanModeCombo->setCurrentIndex(int(s.scanMode()));
        ui->colorSchemeCombo->setCurrentIndex(int(s.colorScheme()));
        ui->multiThemeCheck->setChecked(s.multiTheme());
        ui->cacheCheck->setChecked(s.useCache());

        // Lista temi per confronto
        ui->compareThemesList->setSelectionMode(QAbstractItemView::MultiSelection);
        if (m_registry) {
            const QStringList current = s.compareThemes();
            for (const ThemeInfo &t : m_registry->themes()) {
                auto *item = new QListWidgetItem(t.name, ui->compareThemesList);
                item->setSelected(current.contains(t.name));
            }
        }

        onMultiThemeToggled(s.multiTheme());

        connect(ui->buttonBox, &QDialogButtonBox::accepted,
                this, &SettingsDialog::onAccepted);
        connect(ui->buttonBox, &QDialogButtonBox::rejected,
                this, &QDialog::reject);
        connect(ui->multiThemeCheck, &QCheckBox::toggled,
                this, &SettingsDialog::onMultiThemeToggled);
        connect(ui->clearCacheButton, &QPushButton::clicked,
                this, &SettingsDialog::onClearCache);
    }

    SettingsDialog::~SettingsDialog()
    {
        delete ui;
    }

    void SettingsDialog::onMultiThemeToggled(bool on)
    {
        ui->compareThemesList->setEnabled(on);
    }

    void SettingsDialog::onColorSchemeChanged(int index)
    {
        Q_UNUSED(index);
        // Anteprima immediata: applica il colorScheme al QApplication.
        // Qt 6.8+: QGuiApplication::styleHints()->setColorScheme(...)
        // Per Qt 6.5-6.7 non è disponibile: applichiamo solo alla conferma.
        Q_UNUSED(index);
    }

    void SettingsDialog::onClearCache()
    {
        if (!m_registry)
            return;
        for (const ThemeInfo &t : m_registry->themes())
            IconCache::invalidate(t.name);
        ui->cacheStatusLabel->setText(tr("Cache cleared."));
    }

    void SettingsDialog::onAccepted()
    {
        Settings &s = Settings::instance();
        s.setStartupTheme(ui->themeCombo->currentData().toString());
        s.setIconSize(ui->iconSizeSpin->value());
        s.setScanMode(static_cast<Settings::ScanMode>(
            ui->scanModeCombo->currentIndex()));
        s.setColorScheme(static_cast<Settings::ColorScheme>(
            ui->colorSchemeCombo->currentIndex()));
        s.setMultiTheme(ui->multiThemeCheck->isChecked());
        s.setUseCache(ui->cacheCheck->isChecked());

        QStringList compare;
        for (QListWidgetItem *item : ui->compareThemesList->selectedItems())
            compare << item->text();
        s.setCompareThemes(compare);

        accept();
    }

} // namespace qib
