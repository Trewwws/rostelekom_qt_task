#include "Database.h"

#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>

namespace {

const QString kConnectionName = QStringLiteral("primitives_sqlite");

void setError(QString *error, const QString &message)
{
    if (error) {
        *error = message;
    }
}

} // namespace

Database::~Database()
{
    close();
}

bool Database::open(const QString &dbPath, QString *error)
{
    close();

    const QFileInfo fileInfo(dbPath);
    QDir dir = fileInfo.dir();
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        setError(error, QStringLiteral("Не удалось создать каталог для базы данных: %1")
                            .arg(dir.absolutePath()));
        return false;
    }

    connectionName_ = kConnectionName;
    dbPath_ = fileInfo.absoluteFilePath();

    db_ = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName_);
    db_.setDatabaseName(dbPath_);

    if (!db_.open()) {
        setError(error, QStringLiteral("Не удалось открыть базу данных: %1")
                            .arg(db_.lastError().text()));
        close();
        return false;
    }

    if (!execSql(db_, QStringLiteral("PRAGMA recursive_triggers = OFF;"), error)) {
        close();
        return false;
    }

    if (!initSchema(error)) {
        close();
        return false;
    }

    return true;
}

void Database::close()
{
    if (connectionName_.isEmpty()) {
        return;
    }

    if (db_.isOpen()) {
        db_.close();
    }
    db_ = QSqlDatabase();

    const QString name = connectionName_;
    connectionName_.clear();
    if (QSqlDatabase::contains(name)) {
        QSqlDatabase::removeDatabase(name);
    }
}

QSqlDatabase Database::connection() const
{
    return db_;
}

QString Database::databasePath() const
{
    return dbPath_;
}

int Database::insertShape(const QString &type,
                          double x,
                          double y,
                          double size,
                          int vertexCount,
                          QString *error)
{
    if (!db_.isOpen()) {
        setError(error, QStringLiteral("База данных не открыта."));
        return -1;
    }

    if (!isValidShapeType(type)) {
        setError(error, QStringLiteral("Недопустимый тип фигуры: %1").arg(type));
        return -1;
    }

    if (size <= 0.0) {
        setError(error, QStringLiteral("Размер фигуры должен быть положительным."));
        return -1;
    }

    const int normalizedVertices = (type == QStringLiteral("polygon")) ? vertexCount : 0;
    if (type == QStringLiteral("polygon") && normalizedVertices < 3) {
        setError(error, QStringLiteral("Многоугольник должен иметь не менее 3 вершин."));
        return -1;
    }

    int insertedId = -1;
    {
        QSqlQuery query(db_);
        query.prepare(QStringLiteral(
            "INSERT INTO shapes (type, connected_ids, x, y, size, vertex_count) "
            "VALUES (:type, '', :x, :y, :size, :vertex_count)"));
        query.bindValue(QStringLiteral(":type"), type);
        query.bindValue(QStringLiteral(":x"), x);
        query.bindValue(QStringLiteral(":y"), y);
        query.bindValue(QStringLiteral(":size"), size);
        query.bindValue(QStringLiteral(":vertex_count"), normalizedVertices);

        if (!query.exec()) {
            setError(error, QStringLiteral("Ошибка добавления фигуры: %1")
                                .arg(query.lastError().text()));
            return -1;
        }

        const QVariant lastId = query.lastInsertId();
        if (!lastId.isValid()) {
            setError(error, QStringLiteral("Не удалось получить ID добавленной фигуры."));
            return -1;
        }
        insertedId = lastId.toInt();
    }

    return insertedId;
}

bool Database::updatePositions(const QVector<QPair<int, QPointF>> &updates, QString *error)
{
    if (updates.isEmpty()) {
        return true;
    }

    if (!db_.isOpen()) {
        setError(error, QStringLiteral("База данных не открыта."));
        return false;
    }

    if (!db_.transaction()) {
        setError(error, QStringLiteral("Не удалось начать транзакцию обновления координат: %1")
                            .arg(db_.lastError().text()));
        return false;
    }

    bool ok = true;
    {
        QSqlQuery query(db_);
        query.prepare(QStringLiteral("UPDATE shapes SET x = :x, y = :y WHERE id = :id"));

        for (const auto &entry : updates) {
            query.bindValue(QStringLiteral(":x"), entry.second.x());
            query.bindValue(QStringLiteral(":y"), entry.second.y());
            query.bindValue(QStringLiteral(":id"), entry.first);
            if (!query.exec()) {
                setError(error, QStringLiteral("Ошибка обновления позиции #%1: %2")
                                    .arg(entry.first)
                                    .arg(query.lastError().text()));
                ok = false;
                break;
            }
        }
    }

    if (!ok) {
        db_.rollback();
        return false;
    }

    if (!db_.commit()) {
        setError(error, QStringLiteral("Не удалось зафиксировать транзакцию координат: %1")
                            .arg(db_.lastError().text()));
        db_.rollback();
        return false;
    }

    return true;
}

bool Database::connectShapes(int idA, int idB, QString *error)
{
    if (!db_.isOpen()) {
        setError(error, QStringLiteral("База данных не открыта."));
        return false;
    }

    if (idA <= 0 || idB <= 0 || idA == idB) {
        setError(error, QStringLiteral("Для соединения выберите две разные фигуры."));
        return false;
    }

    if (!db_.transaction()) {
        setError(error, QStringLiteral("Не удалось начать транзакцию соединения: %1")
                            .arg(db_.lastError().text()));
        return false;
    }

    auto readConnected = [&](int id, std::set<int> &outIds, bool &found) -> bool {
        QSqlQuery query(db_);
        query.prepare(QStringLiteral("SELECT connected_ids FROM shapes WHERE id = :id"));
        query.bindValue(QStringLiteral(":id"), id);
        if (!query.exec()) {
            setError(error, QStringLiteral("Ошибка чтения связей фигуры #%1: %2")
                                .arg(id)
                                .arg(query.lastError().text()));
            return false;
        }
        if (!query.next()) {
            found = false;
            return true;
        }
        found = true;

        bool ok = false;
        outIds = parseConnectedIds(query.value(0).toString(), &ok);
        if (!ok) {
            setError(error, QStringLiteral("Повреждённый список связей у фигуры #%1.").arg(id));
            return false;
        }
        return true;
    };

    std::set<int> idsA;
    std::set<int> idsB;
    bool foundA = false;
    bool foundB = false;

    if (!readConnected(idA, idsA, foundA) || !readConnected(idB, idsB, foundB)) {
        db_.rollback();
        return false;
    }

    if (!foundA || !foundB) {
        setError(error, QStringLiteral("Одна из выбранных фигур не найдена в базе данных."));
        db_.rollback();
        return false;
    }

    if (idsA.count(idB) > 0 && idsB.count(idA) > 0) {
        setError(error, QStringLiteral("Фигуры уже соединены."));
        db_.rollback();
        return false;
    }

    idsA.insert(idB);
    idsB.insert(idA);

    auto writeConnected = [&](int id, const std::set<int> &ids) -> bool {
        QSqlQuery query(db_);
        query.prepare(QStringLiteral("UPDATE shapes SET connected_ids = :connected WHERE id = :id"));
        query.bindValue(QStringLiteral(":connected"), formatConnectedIds(ids));
        query.bindValue(QStringLiteral(":id"), id);
        if (!query.exec()) {
            setError(error, QStringLiteral("Ошибка обновления связей фигуры #%1: %2")
                                .arg(id)
                                .arg(query.lastError().text()));
            return false;
        }
        return true;
    };

    if (!writeConnected(idA, idsA) || !writeConnected(idB, idsB)) {
        db_.rollback();
        return false;
    }

    if (!db_.commit()) {
        setError(error, QStringLiteral("Не удалось зафиксировать соединение: %1")
                            .arg(db_.lastError().text()));
        db_.rollback();
        return false;
    }

    return true;
}

bool Database::isValidShapeType(const QString &type)
{
    return type == QStringLiteral("ellipse")
        || type == QStringLiteral("rect")
        || type == QStringLiteral("polygon");
}

std::set<int> Database::parseConnectedIds(const QString &csv, bool *ok)
{
    std::set<int> result;
    const QString trimmedAll = csv.trimmed();
    if (trimmedAll.isEmpty()) {
        if (ok) {
            *ok = true;
        }
        return result;
    }

    const QStringList parts = trimmedAll.split(QLatin1Char(','));
    for (const QString &part : parts) {
        const QString token = part.trimmed();
        if (token.isEmpty()) {
            continue;
        }

        bool valid = false;
        const int id = token.toInt(&valid);
        if (!valid || id <= 0) {
            if (ok) {
                *ok = false;
            }
            return {};
        }
        result.insert(id);
    }

    if (ok) {
        *ok = true;
    }
    return result;
}

QString Database::formatConnectedIds(const std::set<int> &ids)
{
    QStringList parts;
    parts.reserve(static_cast<int>(ids.size()));
    for (int id : ids) {
        parts.append(QString::number(id));
    }
    return parts.join(QLatin1Char(','));
}

bool Database::initSchema(QString *error)
{
    if (!db_.transaction()) {
        setError(error, QStringLiteral("Не удалось начать транзакцию инициализации БД: %1")
                            .arg(db_.lastError().text()));
        return false;
    }

    const QString createTableSql = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS shapes ("
        "    id            INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    type          TEXT    NOT NULL CHECK(type IN ('ellipse', 'rect', 'polygon')),"
        "    connected_ids TEXT    NOT NULL DEFAULT ''"
        "                          CHECK(connected_ids = '' OR connected_ids NOT GLOB '*[^0-9,]*'),"
        "    type_count    INTEGER NOT NULL DEFAULT 0 CHECK(type_count >= 0),"
        "    x             REAL    NOT NULL,"
        "    y             REAL    NOT NULL,"
        "    size          REAL    NOT NULL CHECK(size > 0),"
        "    vertex_count  INTEGER NOT NULL DEFAULT 0"
        "                          CHECK((type = 'polygon' AND vertex_count >= 3)"
        "                             OR (type <> 'polygon' AND vertex_count = 0))"
        ");");

    if (!execSql(db_, createTableSql, error) || !recreateTriggers(db_, error)) {
        db_.rollback();
        return false;
    }

    if (!db_.commit()) {
        setError(error, QStringLiteral("Не удалось завершить инициализацию БД: %1")
                            .arg(db_.lastError().text()));
        db_.rollback();
        return false;
    }

    return true;
}

bool Database::recreateTriggers(QSqlDatabase &db, QString *error)
{
    const QStringList statements = {
        QStringLiteral("DROP TRIGGER IF EXISTS trg_shapes_after_insert;"),
        QStringLiteral(
            "CREATE TRIGGER trg_shapes_after_insert "
            "AFTER INSERT ON shapes "
            "BEGIN "
            "    UPDATE shapes "
            "    SET type_count = (SELECT COUNT(*) FROM shapes WHERE type = NEW.type) "
            "    WHERE type = NEW.type; "
            "END;"),
        QStringLiteral("DROP TRIGGER IF EXISTS trg_shapes_after_delete;"),
        QStringLiteral(
            "CREATE TRIGGER trg_shapes_after_delete "
            "AFTER DELETE ON shapes "
            "BEGIN "
            "    UPDATE shapes "
            "    SET type_count = (SELECT COUNT(*) FROM shapes WHERE type = OLD.type) "
            "    WHERE type = OLD.type; "
            "    UPDATE shapes "
            "    SET connected_ids = trim(replace(',' || connected_ids || ',', ',' || OLD.id || ',', ','), ',') "
            "    WHERE instr(',' || connected_ids || ',', ',' || OLD.id || ',') > 0; "
            "END;"),
        QStringLiteral("DROP TRIGGER IF EXISTS trg_shapes_before_update_type;"),
        QStringLiteral(
            "CREATE TRIGGER trg_shapes_before_update_type "
            "BEFORE UPDATE OF type ON shapes "
            "BEGIN "
            "    SELECT RAISE(ABORT, 'Shape type is immutable'); "
            "END;")
    };

    for (const QString &sql : statements) {
        if (!execSql(db, sql, error)) {
            return false;
        }
    }

    return true;
}

bool Database::execSql(QSqlDatabase &db, const QString &sql, QString *error)
{
    QSqlQuery query(db);
    if (!query.exec(sql)) {
        setError(error, QStringLiteral("SQL ошибка: %1").arg(query.lastError().text()));
        return false;
    }
    return true;
}
