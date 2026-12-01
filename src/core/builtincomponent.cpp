#include "builtincomponent.h"

#include "node.h"

#include <QStringList>
#include <utility>

BuiltInComponent::BuiltInComponent(const QString& idParam, ComponentType typeParam, QGraphicsItem* parent):
    Component(idParam, typeParam, parent)
{
    updateToolTip();
}

void BuiltInComponent::setID(const QString& compIDParam) {
    Component::setID(compIDParam);
    updateToolTip();
}

void BuiltInComponent::addParameter(const QString& keyP, const QString& labelP, const QString& defaultValP) {
    parameters.append(ComponentParameter(keyP, labelP, defaultValP));
    updateToolTip();
}

void BuiltInComponent::setParameters(const QList<ComponentParameter>& newParams) {
    for (const ComponentParameter& param : std::as_const(parameters)) {
        if (param.nodeRef) {
            disconnect(param.nodeRef, nullptr, this, nullptr);
        }
    }

    parameters = newParams;
    syncNodeConnections();
    updateToolTip();
}

void BuiltInComponent::syncNodeConnections() {
    for (ComponentParameter& param: parameters) {
        if (param.mode == ParamMode::Node) {
            if (param.nodeRef) {
                connect(param.nodeRef, &Node::netNameChanged, this, &BuiltInComponent::updateToolTip, Qt::UniqueConnection);
                connect(param.nodeRef, &QObject::destroyed, this, &BuiltInComponent::onReferencedNodeDestroyed, Qt::UniqueConnection);
            }
            else {
                param.mode = ParamMode::Constant;
            }
        }
    }
}

void BuiltInComponent::onReferencedNodeDestroyed(QObject* destroyedObj) {
    bool changed = false;
    for (ComponentParameter& param : parameters) {
        if (param.mode == ParamMode::Node &&
            (param.nodeRef == nullptr || param.nodeRef == destroyedObj)) {
            param.mode = ParamMode::Constant;
            param.nodeRef = nullptr;
            changed = true;
        }
    }
    if (changed) {
        updateToolTip();
    }
}

void BuiltInComponent::updateToolTip() {
    QStringList lines;
    lines.append(getID());

    for (const ComponentParameter& param : std::as_const(parameters)) {
        if (param.mode == ParamMode::Node && param.nodeRef) {
            lines.append(QString("%1: %2")
                             .arg(param.label, param.nodeRef->getNetName()));
        }
        else {
            lines.append(QString("%1: %2")
                             .arg(param.label, param.constantValue));
        }
    }

    setToolTip(lines.join("\n"));
}

QJsonObject BuiltInComponent::toJson() const {
    QJsonObject jsonComponent;

    jsonComponent["id"] = getID();
    jsonComponent["type"] = static_cast<int>(getType());

    jsonComponent["x"] = scenePos().x();
    jsonComponent["y"] = scenePos().y();
    jsonComponent["rotation"] = rotation();

    QJsonObject paramsObj;
    for (const ComponentParameter& param : std::as_const(parameters)) {
        QJsonObject pObj;
        const bool isNodeMode = (param.mode == ParamMode::Node && param.nodeRef);
        pObj["mode"] = isNodeMode ? "node" : "constant";
        pObj["value"] = param.constantValue;
        if (isNodeMode) {
            pObj["nodeId"] = param.nodeRef->getID();
        }
        paramsObj[param.key] = pObj;
    }
    jsonComponent["parameters"] = paramsObj;

    return jsonComponent;
}

void BuiltInComponent::loadParametersFromJson(const QJsonObject& json, const QMap<QString, Node*>& nodeMap) {
    if (!json.contains("parameters") || !json["parameters"].isObject()) {
        updateToolTip();
        return;
    }

    for (const ComponentParameter& param : std::as_const(parameters)) {
        if (param.nodeRef) {
            disconnect(param.nodeRef, nullptr, this, nullptr);
        }
    }

    const QJsonObject paramsObj = json["parameters"].toObject();
    for (ComponentParameter& param : parameters) {
        if (!paramsObj.contains(param.key) || !paramsObj[param.key].isObject()) {
            continue;
        }

        const QJsonObject pObj = paramsObj[param.key].toObject();
        const QString savedVal = pObj["value"].toString().trimmed();
        if (!savedVal.isEmpty()) {
            param.constantValue = savedVal;
        }

        if (pObj["mode"].toString() == "node") {
            Node* targetNode = nodeMap.value(pObj["nodeId"].toString(), nullptr);
            if (targetNode && targetNode->isControlInside()) {
                param.mode = ParamMode::Node;
                param.nodeRef = targetNode;
            }
            else {
                param.mode = ParamMode::Constant;
                param.nodeRef = nullptr;
            }
        }
        else {
            param.mode = ParamMode::Constant;
            param.nodeRef = nullptr;
        }
    }

    syncNodeConnections();
    updateToolTip();
}
