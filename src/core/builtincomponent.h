#ifndef BUILTINCOMPONENT_H
#define BUILTINCOMPONENT_H

#include "component.h"
#include "componentparameter.h"

#include <QList>
#include <QMap>

class Node;

class BuiltInComponent: public Component
{
    Q_OBJECT

public:
    explicit BuiltInComponent(const QString& idParam,
                              ComponentType typeParam,
                              QGraphicsItem* parent = nullptr);
    ~BuiltInComponent() override = default;

    void setID(const QString& compIDParam) override;

    const QList<ComponentParameter>& getParameters() const { return parameters; }
    void setParameters(const QList<ComponentParameter>& newParams);

    void updateToolTip();

    QJsonObject toJson() const override;
    void loadParametersFromJson(const QJsonObject& json, const QMap<QString, Node*>& nodeMap);

protected:
    QList<ComponentParameter> parameters;

    void addParameter(const QString& keyP,
                      const QString& labelP,
                      const QString& defaultValP);

private:
    void syncNodeConnections();

private slots:
    void onReferencedNodeDestroyed(QObject* destroyedObj);
};

#endif // BUILTINCOMPONENT_H
