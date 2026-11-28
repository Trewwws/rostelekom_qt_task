#include "DiagramView.h"

#include <QPainter>
#include <QPoint>
#include <QPointF>
#include <QTransform>
#include <QWheelEvent>
#include <QtGlobal>

DiagramView::DiagramView(QGraphicsScene *scene, QWidget *parent)
    : QGraphicsView(scene, parent)
{
    setRenderHint(QPainter::Antialiasing, true);
    setDragMode(QGraphicsView::RubberBandDrag);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setTransformationAnchor(QGraphicsView::AnchorViewCenter);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
}

double DiagramView::zoomFactor() const
{
    return zoomFactor_;
}

void DiagramView::zoomIn()
{
    zoomBy(kZoomStep, nullptr);
}

void DiagramView::zoomOut()
{
    zoomBy(1.0 / kZoomStep, nullptr);
}

void DiagramView::resetZoom()
{
    setZoomFactor(1.0, nullptr);
}

void DiagramView::wheelEvent(QWheelEvent *event)
{
    if (!event) {
        return;
    }

    if (!(event->modifiers() & Qt::ControlModifier)) {
        QGraphicsView::wheelEvent(event);
        return;
    }

    const int deltaY = event->angleDelta().y();
    if (deltaY == 0) {
        event->accept();
        return;
    }

#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    const QPoint anchorPos = event->position().toPoint();
#else
    const QPoint anchorPos = event->pos();
#endif

    if (deltaY > 0) {
        zoomBy(kZoomStep, &anchorPos);
    } else {
        zoomBy(1.0 / kZoomStep, &anchorPos);
    }
    event->accept();
}

void DiagramView::zoomBy(double multiplier, const QPoint *anchorViewportPos)
{
    setZoomFactor(zoomFactor_ * multiplier, anchorViewportPos);
}

void DiagramView::setZoomFactor(double factor, const QPoint *anchorViewportPos)
{
    const double minZoom = kMinZoom;
    const double maxZoom = kMaxZoom;
    const double clamped = qBound(minZoom, factor, maxZoom);
    if (qFuzzyCompare(clamped, zoomFactor_)) {
        return;
    }

    const QPoint viewCenter = viewport()->rect().center();
    const QPointF oldCenterScene = mapToScene(viewCenter);
    QPointF oldAnchorScene;
    if (anchorViewportPos) {
        oldAnchorScene = mapToScene(*anchorViewportPos);
    }

    zoomFactor_ = clamped;
    setTransform(QTransform::fromScale(zoomFactor_, zoomFactor_));

    if (anchorViewportPos) {
        const QPoint offset = *anchorViewportPos - viewCenter;
        const QPointF desiredCenter(
            oldAnchorScene.x() - static_cast<double>(offset.x()) / zoomFactor_,
            oldAnchorScene.y() - static_cast<double>(offset.y()) / zoomFactor_);
        centerOn(desiredCenter);
    } else {
        centerOn(oldCenterScene);
    }

    emit zoomChanged(zoomFactor_);
}
