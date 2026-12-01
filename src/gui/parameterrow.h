#ifndef PARAMETERROW_H
#define PARAMETERROW_H

#include "componentparameter.h"

#include <QList>
#include <QWidget>

class Node;

namespace Ui {
class ParameterRow;
}

class ParameterRow : public QWidget
{
    Q_OBJECT

public:
    explicit ParameterRow(const ComponentParameter& param,
                          const QList<Node*>& availableControlNodes,
                          QWidget* parent = nullptr);
    ~ParameterRow() override;

    bool isValueMode() const;
    QString getValueText() const;
    Node* getSelectedNode() const;
    void focusAndSelectValue();

private slots:
    void updateInputVisibility();

private:
    Ui::ParameterRow* ui;
    QList<Node*> controlNodes;
};

#endif // PARAMETERROW_H
