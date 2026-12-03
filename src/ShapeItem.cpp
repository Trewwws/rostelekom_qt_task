#include "ShapeItem.h"

#include "DiagramScene.h"

#include <QBrush>
#include <QColor>
#include <QFont>
#include <QFontMetricsF>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <QRectF>
#include <QStyle>
#include <QStyleOptionGraphicsItem>
#include <QtGlobal>

#include <cmath>

namespace {

constexpr double kPi = 3.14159265358979323846;

QColor fillColorForType(const QString &type)
{
    if (type == QStringLiteral("ellipse")) {
        return QColor(QStringLiteral("#5B9BD5"));
    }
    if (type == QStringLiteral("rect")) {
        return QColor(QStringLiteral("#70AD47"));
    }
    return QColor(QStringLiteral("#ED7D31"));
}

QColor borderColorForType(const QString &type)
{
    if (type == QStringLiteral("ellipse")) {
        return QColor(QStringLiteral("#2F5597"));
    }
    if (type == QStringLiteral("rect")) {
        return QColor(QStringLiteral("#385723"));
    }
    return QColor(QStringLiteral("#AE5A21"));
}

} // namespace

ShapeItem::ShapeItem(int id, const QString &type, double size, DiagramScene *scene)
    : id_(id)
    , type_(type)
    , size_(size)
    , ownerScene_(scene)
{
    setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
    setZValue(1.0);
}

int ShapeItem::id() const
{
    return id_;
}

QString ShapeItem::shapeType() const
{
    return type_;
}

double ShapeItem::shapeSize() const
{
    return size_;
}

void ShapeItem::paint(QPainter *painter,
                      const QStyleOptionGraphicsItem *option,
                      QWidget *)
{
    const bool selected = option && (option->state & QStyle::State_Selected);
    const QColor borderColor = selected
        ? QColor(QStringLiteral("#C00000"))
        : borderColorForType(type_);
    const qreal borderWidth = selected ? 2.5 : 1.5;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(fillColorForType(type_));
    painter->setPen(QPen(borderColor, borderWidth));
    painter->drawPath(path());

    painter->setClipPath(path());

    const QString label = QStringLiteral("#%1").arg(id_);
    const qreal maxTextWidth = qMax(8.0, size_ - 8.0);
    QFont font = painter->font();
    font.setBold(true);
    for (int pt = 10; pt >= 6; --pt) {
        font.setPointSize(pt);
        const QFontMetricsF fm(font);
        if (fm.horizontalAdvance(label) <= maxTextWidth || pt == 6) {
            break;
        }
    }

    painter->setFont(font);
    painter->setPen(QColor(QStringLiteral("#111111")));
    painter->drawText(boundingRect(), Qt::AlignCenter, label);
    painter->restore();
}

QVariant ShapeItem::itemChange(GraphicsItemChange change, const QVariant &value)
{
    if (change == ItemPositionHasChanged && ownerScene_ && !ownerScene_->isSyncing()) {
        ownerScene_->onShapeMoved(id_);
    }
    return QGraphicsPathItem::itemChange(change, value);
}

EllipseItem::EllipseItem(int id, double size, DiagramScene *scene)
    : ShapeItem(id, QStringLiteral("ellipse"), size, scene)
{
    setPath(shapePath());
}

QPainterPath EllipseItem::shapePath() const
{
    QPainterPath p;
    p.addEllipse(QRectF(-size_ / 2.0, -size_ / 2.0, size_, size_));
    return p;
}

RectItem::RectItem(int id, double size, DiagramScene *scene)
    : ShapeItem(id, QStringLiteral("rect"), size, scene)
{
    setPath(shapePath());
}

QPainterPath RectItem::shapePath() const
{
    QPainterPath p;
    p.addRect(QRectF(-size_ / 2.0, -size_ / 2.0, size_, size_));
    return p;
}

PolygonItem::PolygonItem(int id, double size, int vertexCount, DiagramScene *scene)
    : ShapeItem(id, QStringLiteral("polygon"), size, scene)
    , vertexCount_(vertexCount)
{
    setPath(shapePath());
}

QPainterPath PolygonItem::shapePath() const
{
    QPolygonF polygon;
    polygon.reserve(vertexCount_);

    const double radius = size_ / 2.0;
    const double step = (2.0 * kPi) / static_cast<double>(vertexCount_);
    for (int i = 0; i < vertexCount_; ++i) {
        const double angle = -kPi / 2.0 + step * static_cast<double>(i);
        polygon.append(QPointF(radius * std::cos(angle), radius * std::sin(angle)));
    }

    QPainterPath p;
    p.addPolygon(polygon);
    p.closeSubpath();
    return p;
}

ShapeItem *createShapeItem(const ShapeRecord &record, DiagramScene *scene)
{
    if (record.type == QStringLiteral("ellipse")) {
        return new EllipseItem(record.id, record.size, scene);
    }
    if (record.type == QStringLiteral("rect")) {
        return new RectItem(record.id, record.size, scene);
    }
    if (record.type == QStringLiteral("polygon")) {
        return new PolygonItem(record.id, record.size, record.vertexCount, scene);
    }
    return nullptr;
}
