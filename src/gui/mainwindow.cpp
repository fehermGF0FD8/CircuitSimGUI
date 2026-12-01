#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "circuit.h"
#include "circuitview.h"
#include "networktopology.h"
#include "projectmanager.h"
#include "snapping.h"
#include "subcircuitcomponent.h"

#include <QActionGroup>
#include <QCloseEvent>
#include <QFileDialog>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QInputDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPointF>
#include <QSet>
#include <QStatusBar>
#include <QString>
#include <QWidget>
#include <QtMath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    setWindowTitle("CircuitSimGUI[*]");
    setWindowModified(false);

    QActionGroup *modeGroup = new QActionGroup(this);
    modeGroup->addAction(ui->placeMode);
    modeGroup->addAction(ui->wireMode);
    modeGroup->setExclusive(true);

    ui->stackedWidget->setCurrentWidget(ui->page);
    ui->tabWidget->clear();

    setupConnections();
    syncUiState();
}

MainWindow::~MainWindow() {
    delete ui;
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (!confirmSaveOrDiscardOpenProject(tr("Exit Application"))) {
        event->ignore();
        return;
    }

    event->accept();
}

void MainWindow::setupConnections() {
    // File menu
    connect(ui->newProject, &QAction::triggered, this, &MainWindow::createNewProject);
    connect(ui->saveProject, &QAction::triggered, this, &MainWindow::saveProject);
    connect(ui->loadProject, &QAction::triggered, this, &MainWindow::loadProject);
    connect(ui->closeProject, &QAction::triggered, this, &MainWindow::closeProject);
    connect(ui->exitApplication, &QAction::triggered, this, &MainWindow::quitApp);

    // Add menu & component library
    connect(ui->newCircuitOrSubcircuit, &QAction::triggered, this, &MainWindow::addCircuit);
    connect(ui->listWidget, &QListWidget::itemDoubleClicked, this, &MainWindow::compLibItemDoubleClicked);

    // Workspace & tabs
    connect(ui->stackedWidget, &QStackedWidget::currentChanged, this, &MainWindow::syncUiState);
    connect(ui->tabWidget, &QTabWidget::currentChanged, this, &MainWindow::syncUiState);
    connect(ui->tabWidget, &QTabWidget::tabCloseRequested, this, &MainWindow::closeTab);

    // View modes
    connect(ui->placeMode, &QAction::toggled, this, &MainWindow::syncUiState);
    connect(ui->wireMode, &QAction::toggled, this, &MainWindow::syncUiState);
}

QList<Circuit*> MainWindow::getAllOpenCircuits() const {
    QList<Circuit*> circuits;
    for (int i = 0; i < ui->tabWidget->count(); ++i) {
        if (auto* view = qobject_cast<CircuitView*>(ui->tabWidget->widget(i))) {
            if (view->getCircuitModel()) {
                circuits.append(view->getCircuitModel());
            }
        }
    }
    return circuits;
}

void MainWindow::clearWorkspace() {
    for (Circuit* c : getAllOpenCircuits()) {
        c->disconnect();
    }

    QList<QWidget*> tabsToDelete;
    while (ui->tabWidget->count() > 0) {
        QWidget* w = ui->tabWidget->widget(0);
        ui->tabWidget->removeTab(0);
        tabsToDelete.append(w);
    }

    for (QWidget* w : tabsToDelete) {
        delete w;
    }

    syncUiState();
    setWindowModified(false);
}

bool MainWindow::confirmSaveOrDiscardOpenProject(const QString& dialogTitle) {
    if (ui->tabWidget->count() == 0 || !isWindowModified()) {
        return true;
    }

    QMessageBox::StandardButton reply = QMessageBox::warning(
        this,
        dialogTitle,
        tr("A project is currently open with active tabs.\n"
           "Do you want to save the current project before closing all open tabs?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save
        );

    if (reply == QMessageBox::Cancel) {
        return false;
    }
    if (reply == QMessageBox::Save) {
        return saveProject();
    }
    return reply == QMessageBox::Discard;
}

void MainWindow::markProjectModified() {
    setWindowModified(true);
}

void MainWindow::createNewProject() {
    if (!confirmSaveOrDiscardOpenProject(tr("New Project"))) return;

    clearWorkspace();

    ui->stackedWidget->setCurrentWidget(ui->page_2);

    if (ui->tabWidget->count() == 0) {
        addCircuit();
    }

    if (ui->tabWidget->count() == 0) {
        ui->stackedWidget->setCurrentWidget(ui->page);
    }

    setWindowModified(false);
}

bool MainWindow::saveProject() {
    const QList<Circuit*> circuits = getAllOpenCircuits();
    if (circuits.isEmpty()) return false;

    QString savePath = QFileDialog::getSaveFileName(
        this, tr("Save Project"), "project.json", tr("JSON files (*.json)"));
    if (savePath.isEmpty()) return false;

    if (!ProjectManager::saveProject(circuits, savePath)) {
        QMessageBox::critical(
            this,
            tr("Save Error"),
            tr("Failed to save the project to:\n%1").arg(savePath)
        );
        return false;
    }

    setWindowModified(false);

    const QStringList warnings = NetworkTopology::collectFloatingWarnings(circuits);
    if (!warnings.isEmpty()) {
        QMessageBox::warning(
            this,
            tr("Floating Network Elements"),
            tr("The project has been saved, but the following connectivity issues were found:\n\n%1")
                .arg(warnings.join("\n"))
        );
    }

    return true;
}

void MainWindow::setupNewTab(CircuitView* view, const QString& tabName) {
    if (!view) return;

    const int index = ui->tabWidget->addTab(view, tabName);
    ui->tabWidget->setCurrentIndex(index);

    ui->placeMode->setChecked(true);
    syncUiState();

    connect(view, &CircuitView::mouseMoved, this, &MainWindow::updateCursorInfo);
    connect(view, &CircuitView::circuitModified, this, &MainWindow::markProjectModified);

    if (Circuit* model = view->getCircuitModel()) {
        connect(model, &Circuit::extNodesChanged, this, &MainWindow::refreshSubcircuitLists);
        connect(model, &Circuit::modified, this, &MainWindow::markProjectModified);
    }
}

void MainWindow::loadProject() {
    if (!confirmSaveOrDiscardOpenProject(tr("Load Project"))) {
        return;
    }

    QString loadPath = QFileDialog::getOpenFileName(
        this, tr("Load Project"), "", tr("JSON files (*.json)"));
    if (loadPath.isEmpty()) return;

    const QList<Circuit*> loadedCircuits = ProjectManager::loadProject(loadPath);
    if (loadedCircuits.isEmpty()) {
        QMessageBox::warning(
            this,
            tr("Load Failed"),
            tr("Could not load any circuits from the selected file:\n%1").arg(loadPath)
        );
        return;
    }

    clearWorkspace();
    ui->stackedWidget->setCurrentWidget(ui->page_2);

    for (Circuit* c : loadedCircuits) {
        CircuitView* circuitView = new CircuitView(c, ui->tabWidget);
        setupNewTab(circuitView, c->getName());
    }
    setWindowModified(false);
}

void MainWindow::closeProject() {
    if(!confirmSaveOrDiscardOpenProject(tr("Close Project"))) {
        return;
    }
    clearWorkspace();
    ui->stackedWidget->setCurrentWidget(ui->page);
}

void MainWindow::addCircuit() {
    const QList<Circuit*> existing = getAllOpenCircuits();
    static const QSet<QString> reservedPrefixes = {
        "R", "G", "C", "I", "V", "N", "B", "X", "Y", "A", "O"
    };

    QString circuitName;
    while (true) {
        bool ok = false;
        circuitName = QInputDialog::getText(
            this, tr("New Circuit/Subcircuit"), tr("Circuit/Subcircuit Name:"),
            QLineEdit::Normal, circuitName, &ok);

        if (!ok) return;

        circuitName = circuitName.trimmed();

        if (circuitName.isEmpty()) {
            int idx = 1;
            do {
                circuitName = QString("Unnamed_%1").arg(idx++);
            }
            while (std::any_of(existing.begin(), existing.end(), [&](Circuit* c) {
                return c->getName().compare(circuitName, Qt::CaseInsensitive) == 0;
            }));
            break;
        }

        if (reservedPrefixes.contains(circuitName.toUpper())) {
            QMessageBox::warning(this, tr("Reserved Name"),
                                 tr("'%1' is a reserved component/node prefix. Choose another name.").arg(circuitName));
            continue;
        }

        const bool isDuplicate = std::any_of(existing.begin(), existing.end(), [&](Circuit* c) {
            return c->getName().compare(circuitName, Qt::CaseInsensitive) == 0;
        });
        if (isDuplicate) {
            QMessageBox::warning(this, tr("Duplicate Name"),
                                 tr("A circuit named '%1' already exists in the project.").arg(circuitName));
            continue;
        }

        break;
    }

    Circuit* circuit = new Circuit(circuitName);
    CircuitView* circuitView = new CircuitView(circuit, ui->tabWidget);
    setupNewTab(circuitView, circuitName);
    setWindowModified(true);
}

void MainWindow::quitApp() {
    // Close the main window (triggers application exit)
    this->close();
}

void MainWindow::closeTab(int index) {
    if (auto* viewToClose = qobject_cast<CircuitView*>(ui->tabWidget->widget(index))) {
        Circuit* target = viewToClose->getCircuitModel();
        for (Circuit* other : getAllOpenCircuits()) {
            if (other != target && other->dependsOn(target)) {
                QMessageBox::warning(this, tr("Subcircuit in Use"),
                                     tr("Cannot close '%1' because it is instantiated inside '%2'.\n"
                                        "Delete its instances first!").arg(target->getName(), other->getName()));
                return;
            }
        }
    }

    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "Close Tab",
                                  "Are you sure you want to close this circuit?\nIf you haven't saved, all changes will be lost!",
                                  QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::No) {
        return;
    }

    // Get the pointer to the widget (the workspace) at the clicked tab's index
    QWidget *tabToClose = ui->tabWidget->widget(index);

    // Remove the tab visually from the QTabWidget bar
    ui->tabWidget->removeTab(index);
    setWindowModified(ui->tabWidget->count() > 0);

    // Delete the actual widget from memory to prevent memory leaks
    if (tabToClose) {
        tabToClose->deleteLater();
    }

    if (ui->tabWidget->count() == 0) {
        ui->stackedWidget->setCurrentWidget(ui->page);
    }
    else {
        syncUiState();
    }
}

void MainWindow::updateCursorInfo(const QPointF& position) {
    QPointF snappedPos = Snapping::snapToGrid(position);

    QString text = QString("X: %1, Y: %2 | Snapped: [%3, %4]")
                    .arg(static_cast<int>(position.x()))
                    .arg(static_cast<int>(position.y()))
                    .arg(static_cast<int>(snappedPos.x()))
                    .arg(static_cast<int>(snappedPos.y()));

    statusBar()->showMessage(text);
}

void MainWindow::syncUiState() {
    const bool inWorkspaceView = (ui->stackedWidget->currentWidget() == ui->page_2);
    const bool hasActiveTabs = (ui->tabWidget->count() > 0);
    CircuitView* currentView = hasActiveTabs ? qobject_cast<CircuitView*>(ui->tabWidget->currentWidget())
                                             : nullptr;
    const bool isCircuitTabActive = (inWorkspaceView && currentView != nullptr);
    const bool isPlaceModeActive = ui->placeMode->isChecked();

    ui->dockWidget->setVisible(isCircuitTabActive && isPlaceModeActive);

    ui->saveProject->setEnabled(inWorkspaceView && hasActiveTabs);
    ui->exportProject->setEnabled(inWorkspaceView && hasActiveTabs);
    ui->closeProject->setEnabled(inWorkspaceView && hasActiveTabs);
    ui->newCircuitOrSubcircuit->setEnabled(inWorkspaceView);
    ui->newController->setEnabled(inWorkspaceView);

    const QList<QAction*> toolbarActions = ui->toolBar->actions();
    const int placeIdx = toolbarActions.indexOf(ui->placeMode);
    if (placeIdx > 0 && toolbarActions[placeIdx - 1]->isSeparator()) {
        toolbarActions[placeIdx - 1]->setVisible(isCircuitTabActive);
    }

    ui->placeMode->setVisible(isCircuitTabActive);
    ui->wireMode->setVisible(isCircuitTabActive);
    ui->placeMode->setEnabled(isCircuitTabActive);
    ui->wireMode->setEnabled(isCircuitTabActive);

    if (isCircuitTabActive) {
        currentView->setViewMode(isPlaceModeActive ? CircuitView::PlaceMode
                                                   : CircuitView::WireMode);
    }
    else {
        statusBar()->clearMessage();
    }

    refreshSubcircuitLists();
}

void MainWindow::compLibItemDoubleClicked(QListWidgetItem* item) {
    CircuitView* currentCircuitView = qobject_cast<CircuitView*>(ui->tabWidget->currentWidget());

    if (!currentCircuitView || !currentCircuitView->scene()) return;

    QPoint centerOfView = currentCircuitView->viewport()->rect().center();
    QPointF scenePos = currentCircuitView->mapToScene(centerOfView);

    QVariant userData = item->data(Qt::UserRole);
    if (Circuit* subCircuit = userData.value<Circuit*>()) {
        currentCircuitView->addSubcircuitAt(subCircuit, scenePos);
        return;
    }

    QString text = item->text();

    NodeType nType;
    bool isNode = true;
    if (text == "N-type Node") nType = NodeType::N;
    else if (text == "B-type Node") nType = NodeType::B;
    else if (text == "X-type Node") nType = NodeType::X;
    else if (text == "Y-type Node") nType = NodeType::Y;
    else if (text == "A-type Node") nType = NodeType::A;
    else if (text == "O-type Node") nType = NodeType::O;
    else isNode = false;

    if (isNode) {
        currentCircuitView->addNodeAt(nType, scenePos);
        return;
    }

    ComponentType cType;
    if (text == "Resistor") cType = ComponentType::Resistor;
    else if (text == "Conductance") cType = ComponentType::Conductance;
    else if (text == "Capacitor") cType = ComponentType::Capacitor;
    else if (text == "Current Source") cType = ComponentType::CurrentSource;
    else if (text == "Voltage Source") cType = ComponentType::VoltageSource;
    //...
    else return;
    currentCircuitView->addComponentAt(cType, scenePos);
}

void MainWindow::refreshSubcircuitLists() {
    const QList<Circuit*> allCircuits = getAllOpenCircuits();

    // contextMenu
    for (int i = 0; i < ui->tabWidget->count(); ++i) {
        auto* view = qobject_cast<CircuitView*>(ui->tabWidget->widget(i));
        if (!view || !view->getCircuitModel()) continue;

        Circuit* targetCircuit = view->getCircuitModel();
        QList<Circuit*> validSubs;
        for (Circuit* candidate : allCircuits) {
            if (candidate && candidate->isSubcircuit() && !candidate->dependsOn(targetCircuit)) {
                validSubs.append(candidate);
            }
        }
        view->setAvailableSubcircuits(validSubs);
    }

    // listWidget
    for (int i = ui->listWidget->count() - 1; i >= 0; --i) {
        if (ui->listWidget->item(i)->data(Qt::UserRole).isValid()) {
            delete ui->listWidget->takeItem(i);
        }
    }

    auto* activeView = qobject_cast<CircuitView*>(ui->tabWidget->currentWidget());
    if (!activeView || !activeView->getCircuitModel()) return;

    Circuit* activeCircuit = activeView->getCircuitModel();
    QList<Circuit*> activeValidSubs;
    for (Circuit* candidate : allCircuits) {
        if (candidate && candidate->isSubcircuit() && !candidate->dependsOn(activeCircuit)) {
            activeValidSubs.append(candidate);
        }
    }

    if (!activeValidSubs.isEmpty()) {
        auto* headerItem = new QListWidgetItem("   --- Subcircuit ---");
        headerItem->setData(Qt::UserRole, "header");
        headerItem->setFlags(Qt::ItemIsEnabled);
        ui->listWidget->addItem(headerItem);

        for (Circuit* sub : activeValidSubs) {
            auto* subItem = new QListWidgetItem(sub->getName());
            subItem->setData(Qt::UserRole, QVariant::fromValue(sub));
            ui->listWidget->addItem(subItem);
        }
    }
}
