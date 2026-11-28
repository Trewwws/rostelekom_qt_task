#pragma once

#include "Database.h"

#include <QMainWindow>
#include <QString>

class QGraphicsView;
class QTableView;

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

    Database db_;
    QString initError_;

    QGraphicsView *view_ = nullptr;
    QTableView *tableView_ = nullptr;
};
