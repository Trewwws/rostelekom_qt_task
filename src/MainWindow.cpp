#include "MainWindow.h"

#include <QGraphicsView>
#include <QSplitter>
#include <QStatusBar>
#include <QTableView>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi();
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Редактор примитивов"));
    resize(1100, 700);

    auto *splitter = new QSplitter(Qt::Horizontal, this);

    view_ = new QGraphicsView(splitter);
    tableView_ = new QTableView(splitter);

    splitter->addWidget(view_);
    splitter->addWidget(tableView_);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);

    setCentralWidget(splitter);
    statusBar()->showMessage(QStringLiteral("Готово"));
}
