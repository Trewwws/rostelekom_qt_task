#include "DiagramScene.h"

#include "ShapeItem.h"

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

    for (const ShapeRecord &rec : records) {
        ShapeItem *item = createShapeItem(rec);
        if (!item) {
            continue;
        }
        item->setPos(rec.x, rec.y);
        addItem(item);
        shapes_.insert(rec.id, item);
    }

    syncing_ = false;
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

void DiagramScene::clearAllItems()
{
    shapes_.clear();
    clear();
}
