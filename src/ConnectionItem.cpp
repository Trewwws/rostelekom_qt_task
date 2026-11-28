#include "ConnectionItem.h"

#include <QColor>
#include <QLineF>
#include <QPen>

ConnectionItem::ConnectionItem(int idA,
                               int idB,
                               const QPointF &posA,
                               const QPointF &posB,
                               QGraphicsItem *parent)
    : QGraphicsLineItem(parent)
    , idA_(idA)
    , idB_(idB)
{
    setFlag(ItemIsSelectable, false);
    setFlag(ItemIsMovable, false);
    setAcceptedMouseButtons(Qt::NoButton);
    setZValue(0.0);
    setPen(QPen(QColor(QStringLiteral("#4A5568")), 2.0));
    setEndpoints(posA, posB);
}

int ConnectionItem::idA() const
{
    return idA_;
}

int ConnectionItem::idB() const
{
    return idB_;
}

void ConnectionItem::setEndpoints(const QPointF &posA, const QPointF &posB)
{
    setLine(QLineF(posA, posB));
}
