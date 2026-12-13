#pragma once

#include <QGraphicsView>
#include <QMouseEvent>
#include <QObject>

class View : public QGraphicsView {
    Q_OBJECT

public:
    View(QWidget *parent = nullptr);

    static constexpr int MIN_ZOOM = 1;
    static constexpr int MAX_ZOOM = 10;

    void setZoom(int zoom);
    int fittingZoom(int maxZoom) const;

private slots:
    void mouseReleaseEvent(QMouseEvent *event);
    void mousePressEvent(QMouseEvent *event);
    void leaveEvent(QEvent *event) override;
};
