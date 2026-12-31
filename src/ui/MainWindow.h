#pragma once

#include <QMainWindow>
#include "src/core/IconEntry.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

namespace qib
{

class ThemeRegistry;
class IconScanner;
class IconModel;
class CategoryModel;
class IconFilterProxy;


class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    void setThemeRegistry(ThemeRegistry *reg);

private slots:
    void onSettings();
    void onIconContextMenu(const QPoint &pos);
    void onThemeChanged(const QString &theme);
    void onSearchChanged(const QString &text);
    void onSizeChanged(int size);
    void onCategorySelected(const QModelIndex &idx);
    void onIconSelected(const QModelIndex &idx);
    void onIconDoubleClicked(const QModelIndex &idx);
    void onCopyName();
    void onCopyFromTheme();
    void onCopyPath();
signals:
    void scanFinished(const QList<IconEntry> &entries);

private:
    QThread *m_scanThread = nullptr;
    void rebuildModel(const QString &theme);
    void updateCount();
    void applySettings();
    Ui::MainWindow *ui;
    ThemeRegistry *m_registry = nullptr;
    IconModel *m_model = nullptr;
    CategoryModel *m_categoryModel = nullptr;
    IconFilterProxy *m_proxy = nullptr;
};

} // namespace qib
