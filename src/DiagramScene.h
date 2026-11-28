#pragma once

#include "Database.h"

#include <QGraphicsScene>
#include <QHash>
#include <QList>
#include <QVector>

class ShapeItem;

class DiagramScene : public QGraphicsScene
{
    Q_OBJECT

public:
    explicit DiagramScene(QObject *parent = nullptr);
    ~DiagramScene() override;

    void syncWithRecords(const QVector<ShapeRecord> &records);

    QList<int> selectedShapeIds() const;
    bool containsShape(int id) const;

private:
    void clearAllItems();

    QHash<int, ShapeItem *> shapes_;
    bool syncing_ = false;
};
