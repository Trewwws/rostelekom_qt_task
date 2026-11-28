#pragma once

#include <QMainWindow>

class QGraphicsView;
class QTableView;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private:
    void setupUi();

    QGraphicsView *view_ = nullptr;
    QTableView *tableView_ = nullptr;
};
