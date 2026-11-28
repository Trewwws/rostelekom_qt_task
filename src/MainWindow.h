#pragma once

#include "Database.h"

#include <QMainWindow>
#include <QString>

class DiagramScene;
class QGraphicsView;
class QTableView;
class ShapeTableModel;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    QString initError() const;

private:
    void setupUi();
    void initDatabase();
    void initModel();
    bool reloadModel();
    void syncSceneWithModel();

    Database db_;
    QString initError_;

    ShapeTableModel *model_ = nullptr;
    DiagramScene *scene_ = nullptr;
    QGraphicsView *view_ = nullptr;
    QTableView *tableView_ = nullptr;
};
