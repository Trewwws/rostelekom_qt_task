#include "DiagramScene.h"

#include "ConnectionItem.h"
#include "ShapeItem.h"

#include <QGraphicsSceneMouseEvent>
#include <QSignalBlocker>
#include <QtGlobal>

DiagramScene::DiagramScene(QObject *parent)
    : QGraphicsScene(parent)
{
    setSceneRect(-1500.0, -1500.0, 3000.0, 3000.0);
}

DiagramScene::~DiagramScene()
{
    clearAllItems();
}

void DiagramScene::syncWithRecords(const QVector<ShapeRecord> &records)
{
    syncing_ = true;
    const QSignalBlocker blocker(this);

    clearAllItems();
    dirtyIds_.clear();

    for (const ShapeRecord &rec : records) {
        ShapeItem *item = createShapeItem(rec, this);
        if (!item) {
            continue;
        }
        item->setPos(rec.x, rec.y);
        addItem(item);
        shapes_.insert(rec.id, item);
    }

    QSet<qint64> seenEdges;
    for (const ShapeRecord &rec : records) {
        auto srcIt = shapes_.constFind(rec.id);
        if (srcIt == shapes_.constEnd()) {
            continue;
        }

        for (int neighborId : rec.connectedIds) {
            if (neighborId == rec.id) {
                continue;
            }
            if (!shapes_.contains(neighborId)) {
                continue;
            }

            const int a = qMin(rec.id, neighborId);
            const int b = qMax(rec.id, neighborId);
            const qint64 edgeKey = (static_cast<qint64>(a) << 32) | static_cast<quint32>(b);
            if (seenEdges.contains(edgeKey)) {
                continue;
            }
            seenEdges.insert(edgeKey);

            auto *conn = new ConnectionItem(a, b, shapes_.value(a)->pos(), shapes_.value(b)->pos());
            addItem(conn);
            connections_.append(conn);
            adjacency_[a].append(conn);
            adjacency_[b].append(conn);
        }
    }

    syncing_ = false;
}

bool DiagramScene::isSyncing() const
{
    return syncing_;
}

void DiagramScene::onShapeMoved(int id)
{
    if (!syncing_) {
        dirtyIds_.insert(id);
    }

    const auto connIt = adjacency_.constFind(id);
    if (connIt != adjacency_.constEnd()) {
        for (ConnectionItem *conn : connIt.value()) {
            ShapeItem *itemA = shapes_.value(conn->idA(), nullptr);
            ShapeItem *itemB = shapes_.value(conn->idB(), nullptr);
            if (itemA && itemB) {
                conn->setEndpoints(itemA->pos(), itemB->pos());
            }
        }
    }
}

QList<int> DiagramScene::selectedShapeIds() const
{
    QList<int> ids;
    const QList<QGraphicsItem *> selected = selectedItems();
    ids.reserve(selected.size());
    for (QGraphicsItem *item : selected) {
        if (auto *shape = dynamic_cast<ShapeItem *>(item)) {
            ids.append(shape->id());
        }
    }
    return ids;
}

bool DiagramScene::containsShape(int id) const
{
    return shapes_.contains(id);
}

void DiagramScene::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    QGraphicsScene::mouseReleaseEvent(event);

    if (dirtyIds_.isEmpty()) {
        return;
    }

    QVector<QPair<int, QPointF>> updates;
    updates.reserve(dirtyIds_.size());
    for (int id : dirtyIds_) {
        auto it = shapes_.constFind(id);
        if (it != shapes_.constEnd() && it.value()) {
            updates.append(qMakePair(id, it.value()->pos()));
        }
    }
    dirtyIds_.clear();

    if (!updates.isEmpty()) {
        emit positionsCommitted(updates);
    }
}

void DiagramScene::clearAllItems()
{
    for (ConnectionItem *conn : connections_) {
        removeItem(conn);
        delete conn;
    }
    connections_.clear();
    adjacency_.clear();
    shapes_.clear();
    clear();
}
