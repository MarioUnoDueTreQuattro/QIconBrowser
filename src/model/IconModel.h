#pragma once

#include "core/IconEntry.h"
#include "model/IconRoles.h"

#include <QAbstractItemModel>
#include <QIcon>

namespace qib
{

class IconModel : public QAbstractItemModel
{
    Q_OBJECT
public:
    explicit IconModel(QObject *parent = nullptr);
    static QString bestPreviewPath(const IconEntry &e);
    void setEntries(QList<IconEntry> entries);
    const QList<IconEntry> &entries() const { return m_entries; }

    QModelIndex index(int row, int column,
        const QModelIndex &parent = {}) const override;
    QModelIndex parent(const QModelIndex &child) const override;
    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index,
        int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    // IconModel.h
    QStringList mimeTypes() const override;
    QMimeData *mimeData(const QModelIndexList &indexes) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
private:
    QList<IconEntry> m_entries;
    mutable QHash<int, QIcon> m_iconCache; // LRU semplice per indice
};

} // namespace qib
