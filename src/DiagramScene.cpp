#include "DiagramScene.h"

#include "ConnectionItem.h"
#include "ShapeItem.h"

#include <QDebug>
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

void DiagramScene::syncWithRecords(const QVector<ShapeRecord> &records, bool isFilterActive)
{
    syncing_ = true;
    const QSignalBlocker blocker(this);

    clearAllItems();
    dirtyIds_.clear();

    QHash<int, const ShapeRecord *> recordsById;
    recordsById.reserve(records.size());

    for (const ShapeRecord &rec : records) {
        ShapeItem *item = createShapeItem(rec, this);
        if (!item) {
            continue;
        }
        item->setPos(rec.x, rec.y);
        addItem(item);
        shapes_.insert(rec.id, item);
        recordsById.insert(rec.id, &rec);
    }

    QSet<qint64> seenEdges;
    for (const ShapeRecord &rec : records) {
        if (!shapes_.contains(rec.id)) {
            continue;
        }

        for (int neighborId : rec.connectedIds) {
            if (neighborId == rec.id) {
                if (!isFilterActive) {
                    qWarning() << "Self-loop ignored for shape" << rec.id;
                }
                continue;
            }
            if (!shapes_.contains(neighborId)) {
                if (!isFilterActive) {
                    qWarning() << "Shape" << rec.id << "references missing neighbor" << neighborId;
                }
                continue;
            }

            const ShapeRecord *neighborRec = recordsById.value(neighborId, nullptr);
            if (!isFilterActive && neighborRec && !neighborRec->connectedIds.count(rec.id)) {
                qWarning() << "Asymmetric connection between" << rec.id << "and" << neighborId;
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

    ShapeItem *moved = shapes_.value(id, nullptr);
    if (moved) {
        const QRectF itemBounds = moved->sceneBoundingRect().adjusted(-120.0, -120.0, 120.0, 120.0);
        if (!sceneRect().contains(itemBounds)) {
            setSceneRect(sceneRect().united(itemBounds));
        }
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

void DiagramScene::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    QGraphicsScene::mousePressEvent(event);
    if (event && event->button() == Qt::LeftButton && selectedItems().isEmpty()) {
        emit emptySpaceClicked();
    }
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
