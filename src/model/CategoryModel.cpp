#include "CategoryModel.h"

#include <QMap>
#include <algorithm>

namespace qib
{

CategoryModel::CategoryModel(QObject *parent) : QAbstractItemModel(parent) {}

void CategoryModel::buildFromEntries(const QList<IconEntry> &entries)
{
    beginResetModel();
    m_root = Node{};
    m_root.name = QStringLiteral("All");
    QMap<QString, int> counts;
    for (const IconEntry &e : entries)
        counts[e.category] += 1;
    // "Tutte" come primo figlio.
    Node allNode;
    allNode.name = QStringLiteral("All");
    allNode.count = entries.size();
    m_root.children.append(allNode);
    // Categorie ordinate alfabeticamente, "sparse" in fondo.
    QStringList keys = counts.keys();
    std::sort(keys.begin(), keys.end(), [](const QString & a, const QString & b)
    {
        if (a == QStringLiteral("sparse")) return false;
        if (b == QStringLiteral("sparse")) return true;
        return a < b;
    });
    for (const QString &k : keys)
    {
        Node n;
        n.name = k;
        n.count = counts[k];
        m_root.children.append(n);
    }
    endResetModel();
}

QModelIndex CategoryModel::index(int row, int column,
    const QModelIndex &parent) const
{
    if (column != 0)
        return {};
    if (!parent.isValid())
    {
        if (row < 0 || row >= m_root.children.size())
            return {};
        return createIndex(row, column, quintptr(0));
    }
    return {};
}

QModelIndex CategoryModel::parent(const QModelIndex &) const { return {}; }

int CategoryModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_root.children.size();
}

int CategoryModel::columnCount(const QModelIndex &) const { return 1; }

QVariant CategoryModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0
        || index.row() >= m_root.children.size())
        return {};
    const Node &n = m_root.children.at(index.row());
    if (role == Qt::DisplayRole)
        return QStringLiteral("%1 (%2)").arg(n.name).arg(n.count);
    return {};
}

QString CategoryModel::categoryForIndex(const QModelIndex &index) const
{
    if (!index.isValid() || index.row() < 0
        || index.row() >= m_root.children.size())
        return {};
    const Node &n = m_root.children.at(index.row());
    if (n.name == QStringLiteral("All"))
        return {};
    return n.name;
}

} // namespace qib
