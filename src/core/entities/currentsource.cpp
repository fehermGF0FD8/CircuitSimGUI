#include "currentsource.h"

#include "componentpainter.h"
#include "componenttype.h"
#include "pin.h"

#include <QPainter>

CurrentSource::CurrentSource(const QString& idParam, QGraphicsItem* parent):
    BuiltInComponent(idParam, ComponentType::CurrentSource, parent) {
    addPin(new Pin(QPointF(-40, 0), this));
    addPin(new Pin(QPointF(40, 0), this));

    addParameter("dc_i0", "DC I0", "0");
    addParameter("dc_i", "DC I", "0");
    addParameter("ac_i", "AC I", "0");
    addParameter("ac_phase", "AC Phase", "0");
}

QRectF CurrentSource::boundingRect() const {
    return ComponentPainter::CURRENTSOURCE_BOUND_RECT;
}

QRectF CurrentSource::getObstacleRect() const {
    return QRectF(-18, -18, 36, 36);
}

void CurrentSource::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    ComponentPainter::drawCurrentSource(painter, isSelected(), id);
}
