#pragma once

#include <QGraphicsLineItem>
#include <QPointF>

class ConnectionItem : public QGraphicsLineItem
{
public:
    ConnectionItem(int idA,
                   int idB,
                   const QPointF &posA,
                   const QPointF &posB,
                   QGraphicsItem *parent = nullptr);

    int idA() const;
    int idB() const;
    void setEndpoints(const QPointF &posA, const QPointF &posB);

private:
    int idA_ = 0;
    int idB_ = 0;
};
