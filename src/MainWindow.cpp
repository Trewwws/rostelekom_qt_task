#include "MainWindow.h"

#include "DiagramScene.h"
#include "ShapeTableModel.h"

#include <QAbstractItemView>
#include <QDebug>
#include <QGraphicsView>
#include <QHeaderView>
#include <QPainter>
#include <QSplitter>
#include <QSqlError>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTableView>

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

    auto *splitter = new QSplitter(Qt::Horizontal, this);

    scene_ = new DiagramScene(this);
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

    setCentralWidget(splitter);
    statusBar()->showMessage(QStringLiteral("Готово"));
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
    tableView_->hideColumn(ShapeTableModel::ColX);
    tableView_->hideColumn(ShapeTableModel::ColY);
    tableView_->hideColumn(ShapeTableModel::ColSize);
    tableView_->hideColumn(ShapeTableModel::ColVertexCount);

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
}
