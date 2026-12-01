#include "parameterrow.h"
#include "ui_parameterrow.h"

#include "node.h"

ParameterRow::ParameterRow(const ComponentParameter& param, const QList<Node*>& availableControlNodes, QWidget* parent):
    QWidget(parent),
    ui(new Ui::ParameterRow),
    controlNodes(availableControlNodes)
{
    ui->setupUi(this);

    ui->paramLabel->setText(param.label + ":");
    ui->valueEdit->setText(param.constantValue);
    ui->valueEdit->setPlaceholderText("Default: " + param.defaultValue);

    int matchedNodeIdx = -1;
    for (int i = 0; i < controlNodes.size(); ++i) {
        Node* cNode = controlNodes[i];
        ui->nodeCombo->addItem(cNode->getNetName());
        if (param.nodeRef && (cNode == param.nodeRef || cNode->getNetName() == param.nodeRef->getNetName())) {
            matchedNodeIdx = i;
        }
    }

    if (controlNodes.isEmpty()) {
        ui->nodeRadio->setEnabled(false);
        ui->nodeRadio->setToolTip("No control nodes (B, A, Y) available in this circuit.");
        ui->valueRadio->setChecked(true);
    }
    else if (param.mode == ParamMode::Node && matchedNodeIdx >= 0) {
        ui->nodeCombo->setCurrentIndex(matchedNodeIdx);
        ui->nodeRadio->setChecked(true);
    }
    else {
        ui->valueRadio->setChecked(true);
    }

    connect(ui->valueRadio, &QRadioButton::toggled, this, &ParameterRow::updateInputVisibility);

    updateInputVisibility();
}

ParameterRow::~ParameterRow() {
    delete ui;
}

bool ParameterRow::isValueMode() const {
    return ui->valueRadio->isChecked();
}

QString ParameterRow::getValueText() const {
    return ui->valueEdit->text().trimmed();
}

Node* ParameterRow::getSelectedNode() const {
    int idx = ui->nodeCombo->currentIndex();
    if (idx >= 0 && idx < controlNodes.size()) {
        return controlNodes[idx];
    }
    return nullptr;
}

void ParameterRow::focusAndSelectValue() {
    ui->valueEdit->setFocus();
    ui->valueEdit->selectAll();
}

void ParameterRow::updateInputVisibility() {
    const bool valueSelected = ui->valueRadio->isChecked();
    ui->valueEdit->setVisible(valueSelected);
    ui->nodeCombo->setVisible(!valueSelected);
}
