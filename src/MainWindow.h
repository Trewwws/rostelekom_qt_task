#pragma once

#include "Database.h"

#include <QMainWindow>
#include <QPair>
#include <QPointF>
#include <QString>
#include <QVector>

class DiagramScene;
class QComboBox;
class QDoubleSpinBox;
class QGraphicsView;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTableView;
class ShapeTableModel;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    QString initError() const;

private slots:
    void onAddShapeClicked();
    void onConnectClicked();
    void onDeleteClicked();
    void onDeleteSceneRequested();
    void onDeleteTableRequested();
    void onCreateTypeChanged();
    void onSceneSelectionChanged();
    void onSceneEmptySpaceClicked();
    void onTableSelectionChanged();
    void onPositionsCommitted(const QVector<QPair<int, QPointF>> &updates);
    void applyFilters();
    void resetFilters();

private:
    void setupUi();
    void setupToolBars();
    void initDatabase();
    void initModel();
    bool reloadModel();
    void syncSceneWithModel();
    void updateActionButtons();
    QList<int> selectedTableShapeIds() const;
    void deleteShapes(const QList<int> &ids);

    Database db_;
    QString initError_;

    ShapeTableModel *model_ = nullptr;
    DiagramScene *scene_ = nullptr;
    QGraphicsView *view_ = nullptr;
    QTableView *tableView_ = nullptr;

    QComboBox *addTypeCombo_ = nullptr;
    QDoubleSpinBox *sizeSpin_ = nullptr;
    QSpinBox *vertexSpin_ = nullptr;
    QPushButton *addBtn_ = nullptr;
    QPushButton *connectBtn_ = nullptr;
    QPushButton *deleteBtn_ = nullptr;

    QLineEdit *idFilterEdit_ = nullptr;
    QComboBox *typeFilterCombo_ = nullptr;
    QSpinBox *countFilterSpin_ = nullptr;
    QPushButton *applyFilterBtn_ = nullptr;
    QPushButton *resetFiltersBtn_ = nullptr;

    int spawnCounter_ = 0;
};
