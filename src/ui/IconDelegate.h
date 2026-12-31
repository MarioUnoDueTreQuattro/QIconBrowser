#pragma once

#include <QStyledItemDelegate>

namespace qib {

    class IconDelegate : public QStyledItemDelegate
    {
        Q_OBJECT
    public:
        explicit IconDelegate(QObject *parent = nullptr);

        QSize sizeHint(const QStyleOptionViewItem &option,
                       const QModelIndex &index) const override;
                       void paint(QPainter *painter,
                                  const QStyleOptionViewItem &option,
                                  const QModelIndex &index) const override;
    };

} // namespace qib
