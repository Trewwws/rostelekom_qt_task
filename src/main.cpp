#include "MainWindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <QMessageBox>
#include <QSqlDatabase>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("PrimitivesEditor"));

    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"))) {
        QMessageBox::critical(
            nullptr,
            QStringLiteral("Ошибка запуска"),
            QStringLiteral("Драйвер SQLite (QSQLITE) недоступен."));
        return 1;
    }

    MainWindow window;
    if (!window.initError().isEmpty()) {
        QMessageBox::critical(
            nullptr,
            QStringLiteral("Ошибка базы данных"),
            window.initError());
        return 1;
    }

    window.show();
    return app.exec();
}
