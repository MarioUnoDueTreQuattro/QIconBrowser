#pragma once

#include <QSortFilterProxyModel>

namespace qib {

    class IconFilterProxy : public QSortFilterProxyModel
    {
        Q_OBJECT
    public:
        explicit IconFilterProxy(QObject *parent = nullptr);

        void setCategoryFilter(const QString &category);

    protected:
        bool filterAcceptsRow(int sourceRow,
                              const QModelIndex &sourceParent) const override;

    private:
        QString m_category; // vuoto = tutte
    };

} // namespace qib
