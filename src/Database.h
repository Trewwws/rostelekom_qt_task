#pragma once

#include <QPair>
#include <QPointF>
#include <QSqlDatabase>
#include <QString>
#include <QVector>

#include <set>

struct ShapeRecord
{
    int id = 0;
    QString type;
    std::set<int> connectedIds;
    int typeCount = 0;
    double x = 0.0;
    double y = 0.0;
    double size = 0.0;
    int vertexCount = 0;
};

class Database
{
public:
    Database() = default;
    ~Database();

    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    bool open(const QString &dbPath, QString *error = nullptr);
    void close();

    QSqlDatabase connection() const;
    QString databasePath() const;

    int insertShape(const QString &type,
                    double x,
                    double y,
                    double size,
                    int vertexCount,
                    QString *error = nullptr);

    bool updatePositions(const QVector<QPair<int, QPointF>> &updates,
                         QString *error = nullptr);

    bool connectShapes(int idA, int idB, QString *error = nullptr);

    static bool isValidShapeType(const QString &type);
    static std::set<int> parseConnectedIds(const QString &csv, bool *ok = nullptr);
    static QString formatConnectedIds(const std::set<int> &ids);

private:
    bool openConnection(const QString &dbPath, QString *error);
    void closeConnectionOnly();
    bool initOrMigrateSchema(bool *needsReset, QString *error);
    bool backupAndRecreate(const QString &dbPath, QString *error);
    bool recreateTriggers(QSqlDatabase &db, QString *error);
    bool execSql(QSqlDatabase &db, const QString &sql, QString *error);

    QString connectionName_;
    QString dbPath_;
    QSqlDatabase db_;
};
