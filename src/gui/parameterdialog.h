#ifndef PARAMETERDIALOG_H
#define PARAMETERDIALOG_H

#include "componentparameter.h"

#include <QDialog>
#include <QList>

class BuiltInComponent;
class Node;
class ParameterRow;

namespace Ui {
class ParameterDialog;
}

class ParameterDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ParameterDialog(BuiltInComponent* component,
                             const QList<Node*>& circuitNodes,
                             QWidget* parent = nullptr);
    ~ParameterDialog() override;

    QList<ComponentParameter> getUpdatedParameters() const { return workingParams; }

    static bool isValidSpiceValue(const QString& text);

public slots:
    void accept() override;

private:
    static QList<Node*> collectControlNodes(const QList<Node*>& circuitNodes);

    Ui::ParameterDialog* ui;
    QList<ComponentParameter> workingParams;
    QList<ParameterRow*> rows;
};

#endif // PARAMETERDIALOG_H
