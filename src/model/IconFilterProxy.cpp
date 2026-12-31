#include "IconFilterProxy.h"
#include "IconRoles.h"

namespace qib
{

IconFilterProxy::IconFilterProxy(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setFilterCaseSensitivity(Qt::CaseInsensitive);
}

void IconFilterProxy::setCategoryFilter(const QString &category)
{
    if (m_category == category)
        return;
    m_category = category;
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    beginFilterChange();
    endFilterChange();
#else
    invalidateFilter();
#endif
}

bool IconFilterProxy::filterAcceptsRow(int sourceRow,
    const QModelIndex &sourceParent) const
{
    const QModelIndex idx = sourceModel()->index(sourceRow, 0, sourceParent);
    if (!idx.isValid())
        return false;
    if (!m_category.isEmpty())
    {
        const QString cat = idx.data(CategoryRole).toString();
        if (cat != m_category)
            return false;
    }
    // Testo: filtra sul nome (case-insensitive) e sulla categoria.
    const QString filter = filterRegularExpression().pattern();
    if (!filter.isEmpty())
    {
        const QString name = idx.data(NameRole).toString();
        const QString cat = idx.data(CategoryRole).toString();
        if (!name.contains(filter, Qt::CaseInsensitive)
            && !cat.contains(filter, Qt::CaseInsensitive))
            return false;
    }
    return true;
}

} // namespace qib
