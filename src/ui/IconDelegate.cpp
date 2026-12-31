#include "IconDelegate.h"
#include "model/IconRoles.h"

#include <QPainter>

namespace qib {

IconDelegate::IconDelegate(QObject *parent)
    : QStyledItemDelegate(parent) {}

QSize IconDelegate::sizeHint(const QStyleOptionViewItem &option,
                             const QModelIndex &index) const
{
    Q_UNUSED(index);
    return QSize(option.rect.width(), option.rect.height());
}

void IconDelegate::paint(QPainter *painter,
                         const QStyleOptionViewItem &option,
                         const QModelIndex &index) const
{
    painter->save();

    // Sfondo selezione
    if (option.state & QStyle::State_Selected) {
        painter->fillRect(option.rect, option.palette.highlight());
    }

    // Icona
    const QIcon icon = index.data(Qt::DecorationRole).value<QIcon>();
    const int iconSize = qMin(option.rect.width(), option.rect.height()) - 24;
    const QRect iconRect(option.rect.x() + (option.rect.width() - iconSize) / 2,
                         option.rect.y() + 4,
                         iconSize, iconSize);
    icon.paint(painter, iconRect, Qt::AlignCenter);

    // Badge SVG/PNG in alto a destra
    const bool scalable = index.data(ScalableRole).toBool();
    const QString badge = scalable ? QStringLiteral("SVG")
                                   : QStringLiteral("PNG");
    const QRect badgeRect(option.rect.right() - 28, option.rect.y() + 2, 26, 14);
    QFont f = painter->font();
    f.setPointSize(7);
    painter->setFont(f);
    painter->setPen(Qt::white);
    painter->fillRect(badgeRect, scalable ? QColor(0, 120, 200)
                                          : QColor(120, 120, 120));
    painter->drawText(badgeRect, Qt::AlignCenter, badge);

    // Nome
    const QString name = index.data(NameRole).toString();
    const QRect textRect(option.rect.x() + 2,
                         iconRect.bottom() + 2,
                         option.rect.width() - 4,
                         option.rect.height() - iconRect.height() - 8);
    painter->setPen((option.state & QStyle::State_Selected)
                        ? option.palette.highlightedText().color()
                        : option.palette.text().color());
    f.setPointSize(8);
    painter->setFont(f);
    painter->drawText(textRect,
                      Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap,
                      name);

    painter->restore();
}

} // namespace qib