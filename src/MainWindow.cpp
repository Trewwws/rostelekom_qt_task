#include "MainWindow.h"

#include "CountIconDelegate.h"
#include "DiagramScene.h"
#include "ShapeTableModel.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDebug>
#include <QDoubleSpinBox>
#include <QGraphicsView>
#include <QHash>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QKeySequence>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QSet>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSplitter>
#include <QSqlError>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTableView>
#include <QToolBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi();
    initDatabase();
    if (initError_.isEmpty()) {
        initModel();
    }
}

MainWindow::~MainWindow()
{
    if (tableView_) {
        tableView_->setModel(nullptr);
    }
    delete model_;
    model_ = nullptr;
    db_.close();
}

QString MainWindow::initError() const
{
    return initError_;
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Редактор примитивов"));
    resize(1100, 700);

    setupToolBars();

    auto *splitter = new QSplitter(Qt::Horizontal, this);

    scene_ = new DiagramScene(this);
    connect(scene_, &DiagramScene::positionsCommitted,
            this, &MainWindow::onPositionsCommitted);
    connect(scene_, &QGraphicsScene::selectionChanged,
            this, &MainWindow::onSceneSelectionChanged);

    view_ = new QGraphicsView(scene_, splitter);
    view_->setRenderHint(QPainter::Antialiasing, true);
    view_->setDragMode(QGraphicsView::RubberBandDrag);
    view_->setViewportUpdateMode(QGraphicsView::FullViewportUpdate);

    tableView_ = new QTableView(splitter);
    tableView_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableView_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    tableView_->setSortingEnabled(false);

    splitter->addWidget(view_);
    splitter->addWidget(tableView_);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);

    auto *sceneDeleteShortcut = new QShortcut(QKeySequence::Delete, view_);
    sceneDeleteShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(sceneDeleteShortcut, &QShortcut::activated,
            this, &MainWindow::onDeleteSceneRequested);

    auto *tableDeleteShortcut = new QShortcut(QKeySequence::Delete, tableView_);
    tableDeleteShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(tableDeleteShortcut, &QShortcut::activated,
            this, &MainWindow::onDeleteTableRequested);

    setCentralWidget(splitter);
    statusBar()->showMessage(QStringLiteral("Готово"));
}

void MainWindow::setupToolBars()
{
    auto *createToolBar = addToolBar(QStringLiteral("Фигуры"));
    createToolBar->setMovable(false);

    createToolBar->addWidget(new QLabel(QStringLiteral(" Тип: "), createToolBar));
    addTypeCombo_ = new QComboBox(createToolBar);
    addTypeCombo_->addItem(QStringLiteral("Эллипс"), QStringLiteral("ellipse"));
    addTypeCombo_->addItem(QStringLiteral("Прямоугольник"), QStringLiteral("rect"));
    addTypeCombo_->addItem(QStringLiteral("Многоугольник"), QStringLiteral("polygon"));
    createToolBar->addWidget(addTypeCombo_);

    createToolBar->addWidget(new QLabel(QStringLiteral("  Размер: "), createToolBar));
    sizeSpin_ = new QDoubleSpinBox(createToolBar);
    sizeSpin_->setRange(30.0, 400.0);
    sizeSpin_->setSingleStep(10.0);
    sizeSpin_->setDecimals(0);
    sizeSpin_->setValue(70.0);
    sizeSpin_->setSuffix(QStringLiteral(" px"));
    createToolBar->addWidget(sizeSpin_);

    createToolBar->addWidget(new QLabel(QStringLiteral("  Вершин: "), createToolBar));
    vertexSpin_ = new QSpinBox(createToolBar);
    vertexSpin_->setRange(3, 24);
    vertexSpin_->setValue(5);
    createToolBar->addWidget(vertexSpin_);

    createToolBar->addSeparator();

    addBtn_ = new QPushButton(QStringLiteral("Добавить"), createToolBar);
    createToolBar->addWidget(addBtn_);

    createToolBar->addSeparator();

    connectBtn_ = new QPushButton(QStringLiteral("Соединить"), createToolBar);
    connectBtn_->setEnabled(false);
    connectBtn_->setToolTip(QStringLiteral("Выделите ровно две фигуры на сцене"));
    createToolBar->addWidget(connectBtn_);

    deleteBtn_ = new QPushButton(QStringLiteral("Удалить"), createToolBar);
    deleteBtn_->setFocusPolicy(Qt::NoFocus);
    deleteBtn_->setEnabled(false);
    deleteBtn_->setToolTip(QStringLiteral("Удалить выделенные фигуры со сцены или из таблицы"));
    createToolBar->addWidget(deleteBtn_);

    connect(addTypeCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onCreateTypeChanged);
    connect(addBtn_, &QPushButton::clicked,
            this, &MainWindow::onAddShapeClicked);
    connect(connectBtn_, &QPushButton::clicked,
            this, &MainWindow::onConnectClicked);
    connect(deleteBtn_, &QPushButton::clicked,
            this, &MainWindow::onDeleteClicked);

    onCreateTypeChanged();
}

void MainWindow::initDatabase()
{
    const QString appDataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString dbPath = appDataDir + QStringLiteral("/shapes.db");

    QString error;
    if (!db_.open(dbPath, &error)) {
        initError_ = error;
        return;
    }

    qInfo() << "Using database:" << db_.databasePath();
    statusBar()->showMessage(QStringLiteral("БД: %1").arg(db_.databasePath()));
}

void MainWindow::initModel()
{
    model_ = new ShapeTableModel(this, db_.connection());
    if (!model_->isValid()) {
        initError_ = QStringLiteral("Модель таблицы shapes не смогла определить первичный ключ или структуру столбцов.");
        return;
    }

    tableView_->setModel(model_);
    tableView_->setItemDelegateForColumn(ShapeTableModel::ColTypeCount,
                                         new CountIconDelegate(tableView_));
    tableView_->hideColumn(ShapeTableModel::ColX);
    tableView_->hideColumn(ShapeTableModel::ColY);
    tableView_->hideColumn(ShapeTableModel::ColSize);
    tableView_->hideColumn(ShapeTableModel::ColVertexCount);

    if (tableView_->selectionModel()) {
        connect(tableView_->selectionModel(), &QItemSelectionModel::selectionChanged,
                this, &MainWindow::onTableSelectionChanged);
    }

    QHeaderView *header = tableView_->horizontalHeader();
    header->setSectionResizeMode(ShapeTableModel::ColId, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(ShapeTableModel::ColType, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(ShapeTableModel::ColConnectedIds, QHeaderView::Stretch);
    header->setSectionResizeMode(ShapeTableModel::ColTypeCount, QHeaderView::ResizeToContents);

    if (!reloadModel()) {
        initError_ = QStringLiteral("Ошибка загрузки таблицы shapes: %1")
                         .arg(model_->lastError().text());
        return;
    }

    syncSceneWithModel();
}

bool MainWindow::reloadModel()
{
    if (!model_->fetchAllRows()) {
        statusBar()->showMessage(QStringLiteral("Ошибка обновления таблицы: %1")
                                     .arg(model_->lastError().text()), 5000);
        return false;
    }
    return true;
}

void MainWindow::syncSceneWithModel()
{
    if (!model_ || !scene_) {
        return;
    }
    scene_->syncWithRecords(model_->allRecords());
    updateActionButtons();
}

void MainWindow::updateActionButtons()
{
    const int sceneSelected = scene_ ? scene_->selectedShapeIds().size() : 0;
    const int tableSelected = selectedTableShapeIds().size();
    if (connectBtn_) {
        connectBtn_->setEnabled(sceneSelected == 2);
    }
    if (deleteBtn_) {
        deleteBtn_->setEnabled(sceneSelected > 0 || tableSelected > 0);
    }
}

void MainWindow::onSceneSelectionChanged()
{
    if (scene_ && !scene_->selectedShapeIds().isEmpty()
        && tableView_ && tableView_->selectionModel()) {
        const QSignalBlocker blocker(tableView_->selectionModel());
        tableView_->clearSelection();
    }
    updateActionButtons();
}

void MainWindow::onTableSelectionChanged()
{
    if (scene_ && !selectedTableShapeIds().isEmpty()) {
        const QSignalBlocker blocker(scene_);
        scene_->clearSelection();
    }
    updateActionButtons();
}

QList<int> MainWindow::selectedTableShapeIds() const
{
    QList<int> ids;
    if (!tableView_ || !tableView_->selectionModel()) {
        return ids;
    }

    const QModelIndexList rows = tableView_->selectionModel()->selectedRows(ShapeTableModel::ColId);
    ids.reserve(rows.size());
    for (const QModelIndex &idx : rows) {
        const int id = idx.data(Qt::EditRole).toInt();
        if (id > 0) {
            ids.append(id);
        }
    }
    return ids;
}

void MainWindow::onDeleteClicked()
{
    const QList<int> sceneIds = scene_ ? scene_->selectedShapeIds() : QList<int>{};
    if (!sceneIds.isEmpty()) {
        deleteShapes(sceneIds);
        return;
    }
    deleteShapes(selectedTableShapeIds());
}

void MainWindow::onDeleteSceneRequested()
{
    if (scene_) {
        deleteShapes(scene_->selectedShapeIds());
    }
}

void MainWindow::onDeleteTableRequested()
{
    deleteShapes(selectedTableShapeIds());
}

void MainWindow::deleteShapes(const QList<int> &ids)
{
    if (ids.isEmpty() || !model_) {
        return;
    }

    if (model_->primaryKey().isEmpty()) {
        statusBar()->showMessage(QStringLiteral("Ошибка: у модели отсутствует первичный ключ."), 5000);
        return;
    }

    while (model_->canFetchMore()) {
        model_->fetchMore();
    }

    QHash<int, int> idToRow;
    const int totalRows = model_->rowCount();
    idToRow.reserve(totalRows);
    for (int row = 0; row < totalRows; ++row) {
        const int id = model_->index(row, ShapeTableModel::ColId).data(Qt::EditRole).toInt();
        idToRow.insert(id, row);
    }

    QList<int> uniqueIds;
    QSet<int> seenIds;
    for (int id : ids) {
        if (!seenIds.contains(id)) {
            seenIds.insert(id);
            uniqueIds.append(id);
        }
    }

    QList<int> rowsToRemove;
    rowsToRemove.reserve(uniqueIds.size());
    for (int id : uniqueIds) {
        auto it = idToRow.constFind(id);
        if (it == idToRow.constEnd()) {
            statusBar()->showMessage(
                QStringLiteral("Фигура #%1 не найдена в текущей выборке таблицы.").arg(id),
                5000);
            return;
        }
        rowsToRemove.append(it.value());
    }

    for (int row : rowsToRemove) {
        if (!model_->removeRow(row)) {
            const QString err = model_->lastError().text();
            model_->revertAll();
            statusBar()->showMessage(QStringLiteral("Ошибка пометки строки для удаления: %1").arg(err), 5000);
            return;
        }
    }

    if (!model_->submitAll()) {
        const QString err = model_->lastError().text();
        model_->revertAll();
        statusBar()->showMessage(QStringLiteral("Ошибка удаления фигур: %1").arg(err), 5000);
        return;
    }

    if (reloadModel()) {
        syncSceneWithModel();
        statusBar()->showMessage(QStringLiteral("Удалено фигур: %1").arg(uniqueIds.size()), 3000);
    }
}

void MainWindow::onConnectClicked()
{
    if (!scene_) {
        return;
    }

    const QList<int> selected = scene_->selectedShapeIds();
    if (selected.size() != 2) {
        statusBar()->showMessage(QStringLiteral("Выделите ровно две фигуры на сцене"), 3000);
        return;
    }

    QString error;
    if (!db_.connectShapes(selected.at(0), selected.at(1), &error)) {
        statusBar()->showMessage(error, 5000);
        return;
    }

    if (reloadModel()) {
        syncSceneWithModel();
        statusBar()->showMessage(
            QStringLiteral("Фигуры #%1 и #%2 соединены").arg(selected.at(0)).arg(selected.at(1)),
            3000);
    }
}

void MainWindow::onCreateTypeChanged()
{
    const bool isPolygon = addTypeCombo_->currentData().toString() == QStringLiteral("polygon");
    vertexSpin_->setEnabled(isPolygon);
}

void MainWindow::onAddShapeClicked()
{
    const QString type = addTypeCombo_->currentData().toString();
    const double size = sizeSpin_->value();
    const int vertices = (type == QStringLiteral("polygon")) ? vertexSpin_->value() : 0;

    const QPointF center = view_->mapToScene(view_->viewport()->rect().center());
    const double offset = (static_cast<double>(spawnCounter_ % 8) - 3.5) * 20.0;
    ++spawnCounter_;

    const QPointF pos(center.x() + offset, center.y() + offset);

    QString error;
    const int newId = db_.insertShape(type, pos.x(), pos.y(), size, vertices, &error);
    if (newId < 0) {
        statusBar()->showMessage(error, 5000);
        return;
    }

    if (reloadModel()) {
        syncSceneWithModel();
        statusBar()->showMessage(QStringLiteral("Добавлена фигура #%1").arg(newId), 3000);
    }
}

void MainWindow::onPositionsCommitted(const QVector<QPair<int, QPointF>> &updates)
{
    QString error;
    if (!db_.updatePositions(updates, &error)) {
        statusBar()->showMessage(error, 5000);
        if (reloadModel()) {
            syncSceneWithModel();
        }
        return;
    }

    statusBar()->showMessage(QStringLiteral("Позиции фигур сохранены"), 2000);
}
