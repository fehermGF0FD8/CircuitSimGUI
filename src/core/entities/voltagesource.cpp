#include "voltagesource.h"

#include "componentpainter.h"
#include "componenttype.h"
#include "pin.h"

#include <QPainter>

VoltageSource::VoltageSource(const QString& idParam, QGraphicsItem* parent):
    BuiltInComponent(idParam, ComponentType::VoltageSource, parent) {
    addPin(new Pin(QPointF(-40, 0), this));
    addPin(new Pin(QPointF(40, 0), this));

    addParameter("dc_v0", "DC V0", "0");
    addParameter("dc_v", "DC V", "0");
    addParameter("ac_v", "AC V", "0");
    addParameter("ac_phase", "AC Phase", "0");
    addParameter("g_internal", "Internal Conductance", "1.0e+010");
}

QRectF VoltageSource::boundingRect() const {
    return ComponentPainter::VOLTAGESOURCE_BOUND_RECT;
}

QRectF VoltageSource::getObstacleRect() const {
    return QRectF(-18, -18, 36, 36);
}

void VoltageSource::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    ComponentPainter::drawVoltageSource(painter, isSelected(), id);
}
