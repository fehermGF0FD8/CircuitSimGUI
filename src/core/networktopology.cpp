#include "networktopology.h"

#include "circuit.h"
#include "component.h"
#include "node.h"
#include "pin.h"
#include "wire.h"

#include <QQueue>
#include <QSet>
#include <QList>

/*
 * Hálózat-összevonó és sziget-kereső algoritmus (Breadth-First Search).
 * A fizikai csatlakozások bejárásának logikája és a Qt konténerekre
 * (QSet, QList) való optimális adaptálása mesterséges intelligencia
 * (Gemini) iránymutatása és kódjavaslata alapján készült.
 */

void NetworkTopology::updateNetworkNames(Node* startNode) {
    if (!startNode) return;

    QSet<Node*> visitedNodes;
    QList<Node*> queue;

    queue.append(startNode);
    visitedNodes.insert(startNode);

    QString smallestID = startNode->getID();

    while (!queue.isEmpty()) {
        Node* current = queue.takeFirst();

        if (current->getID() < smallestID) {
            smallestID = current->getID();
        }

        for (Wire* wire : current->getWires()) {
            Node* neighbor = nullptr;

            if (wire->getStartNode() != nullptr && wire->getStartNode() != current) {
                neighbor = wire->getStartNode();
            } else if (wire->getEndNode() != nullptr && wire->getEndNode() != current) {
                neighbor = wire->getEndNode();
            }

            if (neighbor && !visitedNodes.contains(neighbor)) {
                visitedNodes.insert(neighbor);
                queue.append(neighbor);
            }
        }
    }

    for (Node* node : visitedNodes) {
        node->setNetName(smallestID);
    }
}

QList<QString> NetworkTopology::findFloatingNodes(const QList<Node*>& allNodes) {
    QList<QString> floatingNets;
    QSet<Node*> visited;

    for (Node* startNode : allNodes) {
        if (!startNode || visited.contains(startNode)) continue;

        QQueue<Node*> queue;
        bool hasComponent = false;

        queue.enqueue(startNode);
        visited.insert(startNode);

        while (!queue.isEmpty()) {
            Node* curr = queue.dequeue();

            for (Wire* wire : curr->getWires()) {
                if (!wire) continue;

                if (wire->getStartPin() || wire->getEndPin()) {
                    hasComponent = true;
                }

                Node* otherNode = (wire->getStartNode() == curr)
                                   ? wire->getEndNode()
                                   : wire->getStartNode();

                if (otherNode && !visited.contains(otherNode)) {
                    visited.insert(otherNode);
                    queue.enqueue(otherNode);
                }
            }
        }

        if (!hasComponent) {
            const QString netLabel = startNode->getNetName().isEmpty()
            ? startNode->getID()
            : startNode->getNetName();
            floatingNets.append(QString("%1 (no connected components)")
                                .arg(netLabel));
        }
    }

    return floatingNets;
}

QList<QString> NetworkTopology::findFloatingPins(const QList<Component*>& allComponents) {
    QList<QString> openPins;

    for (Component* comp : allComponents) {
        if (!comp) continue;

        int unconnectedCount = 0;
        for (Pin* pin : comp->getPins()) {
            if (pin && !pin->isConnected()) {
                ++unconnectedCount;
            }
        }

        if (unconnectedCount > 0) {
            openPins.append(QString("%1 (%2 unconnected %3)")
                          .arg(comp->getID())
                          .arg(unconnectedCount)
                          .arg(unconnectedCount == 1 ? "pin" : "pins"));
        }
    }

    return openPins;
}

QStringList NetworkTopology::collectFloatingWarnings(const QList<Circuit*>& circuits) {
    QStringList warnings;

    for (Circuit* circuit : circuits) {
        if (!circuit) continue;

        const QList<QString> floatingNets = findFloatingNodes(circuit->getNodes());
        for (const QString& net : floatingNets) {
            warnings.append(QString("[%1] %2").arg(circuit->getName(), net));
        }

        const QList<QString> openPins = findFloatingPins(circuit->getComponents());
        for (const QString& comp : openPins) {
            warnings.append(QString("[%1] %2").arg(circuit->getName(), comp));
        }
    }

    return warnings;
}
