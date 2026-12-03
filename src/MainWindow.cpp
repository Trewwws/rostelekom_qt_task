#include "MainWindow.h"

#include "CountIconDelegate.h"
#include "DiagramScene.h"
#include "DiagramView.h"
#include "ShapeTableModel.h"

#include <QAbstractItemView>
#include <QColor>
#include <QComboBox>
#include <QDebug>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QIcon>
#include <QItemSelectionModel>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPointF>
#include <QPushButton>
#include <QRectF>
#include <QSet>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSplitter>
#include <QSqlError>
#include <QSqlIndex>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTableView>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QtGlobal>

namespace {

QIcon createMagnifierIcon(int sign)
{
    QPixmap pixmap(20, 20);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    painter.setBrush(QColor(235, 248, 255, 180));
    painter.setPen(QPen(QColor(QStringLiteral("#2D3748")), 1.8, Qt::SolidLine, Qt::RoundCap));
    painter.drawEllipse(QRectF(2.5, 2.5, 10.5, 10.5));
    painter.drawLine(QPointF(11.8, 11.8), QPointF(17.5, 17.5));

    if (sign != 0) {
        painter.setPen(QPen(QColor(QStringLiteral("#2D3748")), 1.6, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(5.2, 7.75), QPointF(10.3, 7.75));
        if (sign > 0) {
            painter.drawLine(QPointF(7.75, 5.2), QPointF(7.75, 10.3));
        }
    }

    return QIcon(pixmap);
}

} // namespace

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
    connect(scene_, &DiagramScene::emptySpaceClicked,
            this, &MainWindow::onSceneEmptySpaceClicked);

    auto *canvasPanel = new QWidget(splitter);
    auto *canvasLayout = new QVBoxLayout(canvasPanel);
    canvasLayout->setContentsMargins(0, 0, 0, 0);
    canvasLayout->setSpacing(2);

    auto *zoomBar = new QWidget(canvasPanel);
    auto *zoomLayout = new QHBoxLayout(zoomBar);
    zoomLayout->setContentsMargins(6, 4, 6, 2);
    zoomLayout->setSpacing(4);

    zoomOutBtn_ = new QToolButton(zoomBar);
    zoomOutBtn_->setFocusPolicy(Qt::NoFocus);
    zoomOutBtn_->setIcon(createMagnifierIcon(-1));
    zoomOutBtn_->setToolTip(QStringLiteral("Отдалить (Ctrl+-)"));

    zoomResetBtn_ = new QPushButton(QStringLiteral("500%"), zoomBar);
    zoomResetBtn_->setFocusPolicy(Qt::NoFocus);
    zoomResetBtn_->setMinimumWidth(zoomResetBtn_->sizeHint().width() + 8);
    zoomResetBtn_->setText(QStringLiteral("100%"));
    zoomResetBtn_->setToolTip(QStringLiteral("Сбросить масштаб до 100% (Ctrl+0)"));

    zoomInBtn_ = new QToolButton(zoomBar);
    zoomInBtn_->setFocusPolicy(Qt::NoFocus);
    zoomInBtn_->setIcon(createMagnifierIcon(1));
    zoomInBtn_->setToolTip(QStringLiteral("Приблизить (Ctrl++)"));

    zoomLayout->addWidget(zoomOutBtn_);
    zoomLayout->addWidget(zoomResetBtn_);
    zoomLayout->addWidget(zoomInBtn_);
    zoomLayout->addStretch();

    view_ = new DiagramView(scene_, canvasPanel);

    canvasLayout->addWidget(zoomBar);
    canvasLayout->addWidget(view_, 1);

    connect(zoomOutBtn_, &QToolButton::clicked,
            view_, &DiagramView::zoomOut);
    connect(zoomResetBtn_, &QPushButton::clicked,
            view_, &DiagramView::resetZoom);
    connect(zoomInBtn_, &QToolButton::clicked,
            view_, &DiagramView::zoomIn);
    connect(view_, &DiagramView::zoomChanged,
            this, &MainWindow::onZoomChanged);

    auto *zoomInShortcut = new QShortcut(QKeySequence::ZoomIn, this);
    connect(zoomInShortcut, &QShortcut::activated,
            view_, &DiagramView::zoomIn);

    auto *zoomInEqualShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+=")), this);
    connect(zoomInEqualShortcut, &QShortcut::activated,
            view_, &DiagramView::zoomIn);

    auto *zoomOutShortcut = new QShortcut(QKeySequence::ZoomOut, this);
    connect(zoomOutShortcut, &QShortcut::activated,
            view_, &DiagramView::zoomOut);

    auto *zoomResetShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+0")), this);
    connect(zoomResetShortcut, &QShortcut::activated,
            view_, &DiagramView::resetZoom);

    tableView_ = new QTableView(splitter);
    tableView_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableView_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    tableView_->setSortingEnabled(false);

    splitter->addWidget(canvasPanel);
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
    auto *zoomStatusHint = new QLabel(QStringLiteral("Масштаб: Ctrl + колесо мыши"), this);
    zoomStatusHint->setContentsMargins(6, 0, 6, 0);
    statusBar()->addPermanentWidget(zoomStatusHint);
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

    addToolBarBreak();

    auto *filterToolBar = addToolBar(QStringLiteral("Фильтры"));
    filterToolBar->setMovable(false);

    filterToolBar->addWidget(new QLabel(QStringLiteral(" Фильтр ID: "), filterToolBar));
    idFilterEdit_ = new QLineEdit(filterToolBar);
    idFilterEdit_->setPlaceholderText(QStringLiteral("Например: 1, 3, 5"));
    idFilterEdit_->setClearButtonEnabled(true);
    idFilterEdit_->setMinimumWidth(160);
    filterToolBar->addWidget(idFilterEdit_);

    filterToolBar->addWidget(new QLabel(QStringLiteral("  Тип: "), filterToolBar));
    typeFilterCombo_ = new QComboBox(filterToolBar);
    typeFilterCombo_->addItem(QStringLiteral("Любой"), QString());
    typeFilterCombo_->addItem(QStringLiteral("Эллипс"), QStringLiteral("ellipse"));
    typeFilterCombo_->addItem(QStringLiteral("Прямоугольник"), QStringLiteral("rect"));
    typeFilterCombo_->addItem(QStringLiteral("Многоугольник"), QStringLiteral("polygon"));
    filterToolBar->addWidget(typeFilterCombo_);

    filterToolBar->addWidget(new QLabel(QStringLiteral("  Количество: "), filterToolBar));
    countFilterSpin_ = new QSpinBox(filterToolBar);
    countFilterSpin_->setRange(0, 999999);
    countFilterSpin_->setValue(0);
    countFilterSpin_->setSpecialValueText(QStringLiteral("Любой"));
    filterToolBar->addWidget(countFilterSpin_);

    filterToolBar->addSeparator();

    applyFilterBtn_ = new QPushButton(QStringLiteral("Применить"), filterToolBar);
    filterToolBar->addWidget(applyFilterBtn_);

    resetFiltersBtn_ = new QPushButton(QStringLiteral("Сбросить фильтры"), filterToolBar);
    resetFiltersBtn_->setFocusPolicy(Qt::NoFocus);
    filterToolBar->addWidget(resetFiltersBtn_);

    connect(idFilterEdit_, &QLineEdit::returnPressed,
            this, &MainWindow::applyFilters);
    connect(idFilterEdit_, &QLineEdit::editingFinished,
            this, &MainWindow::applyFilters);
    connect(applyFilterBtn_, &QPushButton::clicked,
            this, &MainWindow::applyFilters);
    connect(typeFilterCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::applyFilters);
    connect(countFilterSpin_, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::applyFilters);
    connect(resetFiltersBtn_, &QPushButton::clicked,
            this, &MainWindow::resetFilters);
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
    const bool filterActive = !model_->filter().isEmpty();
    scene_->syncWithRecords(model_->allRecords(), filterActive);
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

void MainWindow::onSceneEmptySpaceClicked()
{
    if (tableView_ && tableView_->selectionModel() && !selectedTableShapeIds().isEmpty()) {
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
        if (!model_->filter().isEmpty() && !scene_->containsShape(newId)) {
            statusBar()->showMessage(
                QStringLiteral("Фигура #%1 добавлена, но скрыта текущим фильтром").arg(newId),
                5000);
        } else {
            statusBar()->showMessage(QStringLiteral("Добавлена фигура #%1").arg(newId), 3000);
        }
    }
}

void MainWindow::applyFilters()
{
    if (!model_) {
        return;
    }

    QStringList conditions;

    const QString rawIds = idFilterEdit_->text().trimmed();
    if (!rawIds.isEmpty()) {
        constexpr int kMaxFilterIds = 500;
        const QStringList parts = rawIds.split(QLatin1Char(','));
        QStringList validTokens;
        QSet<int> seen;

        for (const QString &part : parts) {
            const QString token = part.trimmed();
            if (token.isEmpty()) {
                continue;
            }
            bool ok = false;
            const int idVal = token.toInt(&ok);
            if (!ok || idVal <= 0) {
                statusBar()->showMessage(
                    QStringLiteral("Некорректный ID в фильтре: \"%1\"").arg(token),
                    5000);
                return;
            }
            if (!seen.contains(idVal)) {
                seen.insert(idVal);
                validTokens.append(QString::number(idVal));
                if (validTokens.size() > kMaxFilterIds) {
                    statusBar()->showMessage(
                        QStringLiteral("Слишком много значений в фильтре ID (максимум %1).")
                            .arg(kMaxFilterIds),
                        5000);
                    return;
                }
            }
        }

        if (validTokens.isEmpty()) {
            statusBar()->showMessage(
                QStringLiteral("Некорректный фильтр ID: укажите целые положительные числа."),
                5000);
            return;
        }

        conditions.append(QStringLiteral("id IN (%1)").arg(validTokens.join(QStringLiteral(", "))));
    }

    const QString typeFilter = typeFilterCombo_->currentData().toString();
    if (!typeFilter.isEmpty()) {
        if (!Database::isValidShapeType(typeFilter)) {
            statusBar()->showMessage(QStringLiteral("Некорректный тип в фильтре."), 5000);
            return;
        }
        conditions.append(QStringLiteral("type = '%1'").arg(typeFilter));
    }

    const int countFilter = countFilterSpin_->value();
    if (countFilter > 0) {
        conditions.append(QStringLiteral("type_count = %1").arg(countFilter));
    }

    const QString filterSql = conditions.join(QStringLiteral(" AND "));
    model_->setFilter(filterSql);

    if (reloadModel()) {
        syncSceneWithModel();
        if (filterSql.isEmpty()) {
            statusBar()->showMessage(
                QStringLiteral("Фильтры сброшены (показано: %1)").arg(model_->rowCount()),
                3000);
        } else {
            statusBar()->showMessage(
                QStringLiteral("Фильтр применён (показано: %1)").arg(model_->rowCount()),
                3000);
        }
    }
}

void MainWindow::resetFilters()
{
    {
        const QSignalBlocker b1(idFilterEdit_);
        const QSignalBlocker b2(typeFilterCombo_);
        const QSignalBlocker b3(countFilterSpin_);
        idFilterEdit_->clear();
        typeFilterCombo_->setCurrentIndex(0);
        countFilterSpin_->setValue(0);
    }
    applyFilters();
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

void MainWindow::onZoomChanged(double factor)
{
    if (zoomResetBtn_) {
        zoomResetBtn_->setText(QStringLiteral("%1%").arg(qRound(factor * 100.0)));
    }
    if (zoomInBtn_) {
        zoomInBtn_->setEnabled(factor < DiagramView::kMaxZoom - 1e-6);
    }
    if (zoomOutBtn_) {
        zoomOutBtn_->setEnabled(factor > DiagramView::kMinZoom + 1e-6);
    }
}
