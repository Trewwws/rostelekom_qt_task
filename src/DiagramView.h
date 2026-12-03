#pragma once

#include <QGraphicsView>

class QGraphicsScene;
class QPoint;
class QWheelEvent;

class DiagramView : public QGraphicsView
{
    Q_OBJECT

public:
    static constexpr double kMinZoom = 0.2;
    static constexpr double kMaxZoom = 5.0;
    static constexpr double kZoomStep = 1.25;

    explicit DiagramView(QGraphicsScene *scene, QWidget *parent = nullptr);

    double zoomFactor() const;

public slots:
    void zoomIn();
    void zoomOut();
    void resetZoom();

signals:
    void zoomChanged(double factor);

protected:
    void wheelEvent(QWheelEvent *event) override;

private:
    void setZoomFactor(double factor, const QPoint *anchorViewportPos = nullptr);
    void zoomBy(double multiplier, const QPoint *anchorViewportPos = nullptr);

    double zoomFactor_ = 1.0;
};
