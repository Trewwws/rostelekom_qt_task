#include "MainWindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QtGlobal>

int main(int argc, char *argv[])
{
#if defined(Q_OS_LINUX) && QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    if (qEnvironmentVariableIsEmpty("GDK_BACKEND")
        && !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY")
        && !qEnvironmentVariableIsEmpty("DISPLAY")) {
        const QByteArray desktop = qgetenv("XDG_CURRENT_DESKTOP").toLower();
        if (desktop.contains("gnome")) {
            qputenv("GDK_BACKEND", "x11");
        }
    }
#endif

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
