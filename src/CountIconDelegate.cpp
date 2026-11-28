#include "CountIconDelegate.h"

#include "ShapeTableModel.h"

#include <QApplication>
#include <QColor>
#include <QPainter>
#include <QPen>
#include <QPolygonF>
#include <QRectF>
#include <QStyle>

#include <cmath>

namespace {

constexpr double kPi = 3.14159265358979323846;

int iconCountForValue(int count)
{
    if (count <= 0) {
        return 0;
    }
    if (count <= 3) {
        return 1;
    }
    if (count <= 10) {
        return 2;
    }
    return 3;
}

QColor fillColor(const QString &type)
{
    if (type == QStringLiteral("ellipse")) {
        return QColor(QStringLiteral("#5B9BD5"));
    }
    if (type == QStringLiteral("rect")) {
        return QColor(QStringLiteral("#70AD47"));
    }
    return QColor(QStringLiteral("#ED7D31"));
}

QColor strokeColor(const QString &type)
{
    if (type == QStringLiteral("ellipse")) {
        return QColor(QStringLiteral("#2F5597"));
    }
    if (type == QStringLiteral("rect")) {
        return QColor(QStringLiteral("#385723"));
    }
    return QColor(QStringLiteral("#AE5A21"));
}

void drawShapeIcon(QPainter *painter, const QRectF &rect, const QString &type)
{
    painter->setBrush(fillColor(type));
    painter->setPen(QPen(strokeColor(type), 1.2));

    if (type == QStringLiteral("ellipse")) {
        painter->drawEllipse(rect);
        return;
    }
    if (type == QStringLiteral("rect")) {
        painter->drawRect(rect);
        return;
    }

    QPolygonF pentagon;
    pentagon.reserve(5);
    const QPointF center = rect.center();
    const double radius = rect.width() / 2.0;
    const double step = (2.0 * kPi) / 5.0;
    for (int i = 0; i < 5; ++i) {
        const double angle = -kPi / 2.0 + step * static_cast<double>(i);
        pentagon.append(QPointF(center.x() + radius * std::cos(angle),
                                center.y() + radius * std::sin(angle)));
    }
    painter->drawPolygon(pentagon);
}

} // namespace

CountIconDelegate::CountIconDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

void CountIconDelegate::paint(QPainter *painter,
                              const QStyleOptionViewItem &option,
                              const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    opt.text.clear();

    const QStyle *style = option.widget ? option.widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, option.widget);

    const int count = index.data(Qt::EditRole).toInt();
    const int icons = iconCountForValue(count);
    if (icons <= 0) {
        return;
    }

    const QString type = index.sibling(index.row(), ShapeTableModel::ColType)
                             .data(Qt::EditRole)
                             .toString();

    constexpr int kIconSize = 14;
    constexpr int kSpacing = 4;
    constexpr int kLeftMargin = 6;

    const int startX = option.rect.left() + kLeftMargin;
    const int topY = option.rect.top() + (option.rect.height() - kIconSize) / 2;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    for (int i = 0; i < icons; ++i) {
        const QRectF iconRect(startX + i * (kIconSize + kSpacing),
                              topY,
                              kIconSize,
                              kIconSize);
        drawShapeIcon(painter, iconRect, type);
    }

    painter->restore();
}

QSize CountIconDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const
{
    return QSize(62, 24);
}
