#ifndef NETWORKTOPOLOGY_H
#define NETWORKTOPOLOGY_H

#include <QList>
#include <QString>

class Circuit;
class Component;
class Node;

namespace NetworkTopology
{
    /*
    struct ComponentConnection {
        QString componentID;
        QString componentType;
        QList<QString> netNames;
    };
    */

    void updateNetworkNames(Node* startNode);
    // QList<ComponentConnection> generateNetlist(const QList<Component*>& allComponents);
    // bool checkForShortCircuits(const QList<Component*>& allComponents);
    QList<QString> findFloatingNodes(const QList<Node*>& allNodes);
    QList<QString> findFloatingPins(const QList<Component*>& allComponents);
    QStringList collectFloatingWarnings(const QList<Circuit*>& circuits);
    // void applyGroundReference(Component* groundComponent);
};

#endif // NETWORKTOPOLOGY_H
