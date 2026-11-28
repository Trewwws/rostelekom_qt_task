#include "DiagramScene.h"

#include "ShapeItem.h"

#include <QGraphicsSceneMouseEvent>
#include <QSignalBlocker>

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
    shapes_.clear();
    clear();
}
