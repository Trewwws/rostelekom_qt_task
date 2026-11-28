#pragma once

#include "Database.h"

#include <QGraphicsPathItem>
#include <QPainterPath>
#include <QString>

class DiagramScene;

class ShapeItem : public QGraphicsPathItem
{
public:
    ShapeItem(int id, const QString &type, double size, DiagramScene *scene);
    ~ShapeItem() override = default;

    int id() const;
    QString shapeType() const;
    double shapeSize() const;

    virtual QPainterPath shapePath() const = 0;

    void paint(QPainter *painter,
               const QStyleOptionGraphicsItem *option,
               QWidget *widget = nullptr) override;

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;

    int id_ = 0;
    QString type_;
    double size_ = 0.0;
    DiagramScene *ownerScene_ = nullptr;
};

class EllipseItem : public ShapeItem
{
public:
    EllipseItem(int id, double size, DiagramScene *scene);
    QPainterPath shapePath() const override;
};

class RectItem : public ShapeItem
{
public:
    RectItem(int id, double size, DiagramScene *scene);
    QPainterPath shapePath() const override;
};

class PolygonItem : public ShapeItem
{
public:
    PolygonItem(int id, double size, int vertexCount, DiagramScene *scene);
    QPainterPath shapePath() const override;

private:
    int vertexCount_ = 3;
};

ShapeItem *createShapeItem(const ShapeRecord &record, DiagramScene *scene);
