#ifndef COMPONENTPARAMETER_H
#define COMPONENTPARAMETER_H

#include "node.h"

#include <QPointer>
#include <QString>

enum class ParamMode {
    Constant,
    Node
};

struct ComponentParameter {
    QString key;
    QString label;
    QString defaultValue;
    ParamMode mode = ParamMode::Constant;
    QString constantValue;
    QPointer<Node> nodeRef = nullptr;

    ComponentParameter() = default;

    ComponentParameter(const QString& keyP, const QString& labelP, const QString& defaultValP):
        key(keyP), //JSON
        label(labelP), //GUI
        defaultValue(defaultValP),
        mode(ParamMode::Constant),
        constantValue(defaultValP),
        nodeRef(nullptr)
    {}

    QString effectiveValue() const {
        if (mode == ParamMode::Node && nodeRef) {
            return nodeRef->getNetName();
        }
        return constantValue;
    }

    bool operator==(const ComponentParameter& other) const {
        return key == other.key &&
               mode == other.mode &&
               constantValue == other.constantValue &&
               nodeRef == other.nodeRef;
    }

    bool operator!=(const ComponentParameter& other) const {
        return !(*this == other);
    }
};

#endif // COMPONENTPARAMETER_H
