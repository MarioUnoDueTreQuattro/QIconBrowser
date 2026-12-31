#pragma once

#include <QDialog>

QT_BEGIN_NAMESPACE
namespace Ui { class SettingsDialog; }
QT_END_NAMESPACE

namespace qib {

    class ThemeRegistry;

    class SettingsDialog : public QDialog
    {
        Q_OBJECT
    public:
        explicit SettingsDialog(ThemeRegistry *registry,
                                QWidget *parent = nullptr);
        ~SettingsDialog() override;

    private slots:
        void onAccepted();
        void onColorSchemeChanged(int index);
        void onMultiThemeToggled(bool on);
        void onClearCache();

    private:
        Ui::SettingsDialog *ui;
        ThemeRegistry *m_registry;
    };

} // namespace qib
