#include "parameterdialog.h"
#include "ui_parameterdialog.h"

#include "builtincomponent.h"
#include "node.h"
#include "parameterrow.h"

#include <QDialogButtonBox>
#include <QMap>
#include <QMessageBox>
#include <algorithm>
#include <cmath>

namespace {
    bool compareNodesByNetName(const Node* a, const Node* b) {
        const QString netA = a->getNetName();
        const QString netB = b->getNetName();
        const int sepA = netA.lastIndexOf('_');
        const int sepB = netB.lastIndexOf('_');

        const QString prefA = (sepA != -1) ? netA.left(sepA) : netA;
        const QString prefB = (sepB != -1) ? netB.left(sepB) : netB;
        if (prefA.compare(prefB, Qt::CaseInsensitive) != 0) {
            return prefA.compare(prefB, Qt::CaseInsensitive) < 0;
        }

        const int numA = (sepA != -1) ? netA.mid(sepA + 1).toInt() : 0;
        const int numB = (sepB != -1) ? netB.mid(sepB + 1).toInt() : 0;
        return numA < numB;
    }
}

// Populates the Designer dialog with one ParameterRow per component parameter
ParameterDialog::ParameterDialog(BuiltInComponent* component, const QList<Node*>& circuitNodes, QWidget* parent):
    QDialog(parent),
    ui(new Ui::ParameterDialog)
{
    ui->setupUi(this);

    if (component) {
        workingParams = component->getParameters();
        setWindowTitle("Edit Parameters - " + component->getID());
    }

    const QList<Node*> controlNodes = collectControlNodes(circuitNodes);

    for (int i = 0; i < workingParams.size(); ++i) {
        ParameterRow* row = new ParameterRow(workingParams[i], controlNodes, this);
        ui->rowsLayout->addWidget(row);
        rows.append(row);
    }

    ui->rowsLayout->addStretch();
    adjustSize();

    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &ParameterDialog::accept, Qt::UniqueConnection);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &ParameterDialog::reject, Qt::UniqueConnection);
}

ParameterDialog::~ParameterDialog() {
    delete ui;
}

// Checks whether a string is a valid SPICE number with an optional scale suffix
bool ParameterDialog::isValidSpiceValue(const QString& text) {
    QString cleaned = text.trimmed();
    if (cleaned.isEmpty() || cleaned.contains(' ') || cleaned.contains('\t')) {
        return false;
    }
    if (cleaned.startsWith('\'') || cleaned.endsWith('\'')) {
        return false;
    }

    cleaned.remove('\'');
    cleaned = cleaned.toLower();

    bool hasSuffix = false;
    if (cleaned.endsWith("meg")) {
        cleaned.chop(3);
        hasSuffix = true;
    }
    else if (!cleaned.isEmpty()) {
        const QString suffixes = "fpnumkgt";
        if (suffixes.contains(cleaned.back())) {
            cleaned.chop(1);
            hasSuffix = true;
        }
    }

    if (hasSuffix && cleaned.contains('e')) {
        return false;
    }

    bool ok = false;
    const double val = cleaned.toDouble(&ok);
    return ok && std::isfinite(val);
}

// Collects unique control-capable nets (B, A, Y) sorted by net name
QList<Node*> ParameterDialog::collectControlNodes(const QList<Node*>& circuitNodes) {
    QMap<QString, Node*> uniqueNets;
    for (Node* node : circuitNodes) {
        if (!node || !node->isControlInside()) continue;

        const QString net = node->getNetName();
        if (!uniqueNets.contains(net) || node->getID() == net) {
            uniqueNets[net] = node;
        }
    }

    QList<Node*> sortedNodes = uniqueNets.values();
    std::sort(sortedNodes.begin(), sortedNodes.end(), compareNodesByNetName);
    return sortedNodes;
}

// Validates all rows on OK and only closes the dialog if every input is valid
void ParameterDialog::accept() {
    for (int i = 0; i < rows.size(); ++i) {
        ParameterRow* row = rows[i];
        ComponentParameter& param = workingParams[i];
        const QString enteredText = row->getValueText();

        if (row->isValueMode()) {
            if (!isValidSpiceValue(enteredText)) {
                QMessageBox::warning(
                    this,
                    tr("Invalid Parameter Value"),
                    tr("'%1' is not a valid SPICE value for '%2'.\n\n"
                       "Examples: 10k, 1m, 1MEG, 0.25, 1e6, 1.0e+010")
                        .arg(enteredText, param.label)
                    );
                row->focusAndSelectValue();
                return;
            }
            param.mode = ParamMode::Constant;
            param.constantValue = enteredText;
            param.nodeRef = nullptr;
        }
        else {
            Node* selectedNode = row->getSelectedNode();
            if (!selectedNode) {
                QMessageBox::warning(
                    this,
                    tr("Invalid Node Selection"),
                    tr("Please select a valid control node for '%1'.").arg(param.label)
                    );
                return;
            }
            param.mode = ParamMode::Node;
            param.nodeRef = selectedNode;
            if (isValidSpiceValue(enteredText)) {
                param.constantValue = enteredText;
            }
        }
    }

    QDialog::accept();
}
