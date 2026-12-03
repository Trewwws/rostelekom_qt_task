#pragma once

#include "Database.h"

#include <QGraphicsScene>
#include <QHash>
#include <QList>
#include <QPair>
#include <QPointF>
#include <QSet>
#include <QVector>

class ConnectionItem;
class QGraphicsSceneMouseEvent;
class ShapeItem;

class DiagramScene : public QGraphicsScene
{
    Q_OBJECT

public:
    explicit DiagramScene(QObject *parent = nullptr);
    ~DiagramScene() override;

    void syncWithRecords(const QVector<ShapeRecord> &records, bool isFilterActive);

    bool isSyncing() const;
    void onShapeMoved(int id);

    QList<int> selectedShapeIds() const;
    bool containsShape(int id) const;

signals:
    void positionsCommitted(const QVector<QPair<int, QPointF>> &updates);
    void emptySpaceClicked();

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;

private:
    void clearAllItems();

    QHash<int, ShapeItem *> shapes_;
    QHash<int, QList<ConnectionItem *>> adjacency_;
    QList<ConnectionItem *> connections_;
    QSet<int> dirtyIds_;
    bool syncing_ = false;
};
