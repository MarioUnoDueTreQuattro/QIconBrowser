#pragma once

#include "core/IconEntry.h"

#include <QAbstractItemModel>
#include <QList>

namespace qib {

    class CategoryModel : public QAbstractItemModel
    {
        Q_OBJECT
    public:
        explicit CategoryModel(QObject *parent = nullptr);

        void buildFromEntries(const QList<IconEntry> &entries);

        QModelIndex index(int row, int column,
                          const QModelIndex &parent = {}) const override;
                          QModelIndex parent(const QModelIndex &child) const override;
                          int rowCount(const QModelIndex &parent = {}) const override;
                          int columnCount(const QModelIndex &parent = {}) const override;
                          QVariant data(const QModelIndex &index,
                                        int role = Qt::DisplayRole) const override;

                                        QString categoryForIndex(const QModelIndex &index) const;

    private:
        struct Node {
            QString name;
            int count = 0;
            QList<Node> children;
        };
        Node m_root;
    };

} // namespace qib
