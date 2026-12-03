#include "ShapeTableModel.h"

#include <QDebug>
#include <QSqlIndex>
#include <QSqlRecord>

ShapeTableModel::ShapeTableModel(QObject *parent, const QSqlDatabase &db)
    : QSqlTableModel(parent, db)
{
    setTable(QStringLiteral("shapes"));
    setEditStrategy(QSqlTableModel::OnManualSubmit);
    setSort(ColId, Qt::AscendingOrder);

    valid_ = verifyColumns();

    setHeaderData(ColId, Qt::Horizontal, QStringLiteral("ID"));
    setHeaderData(ColType, Qt::Horizontal, QStringLiteral("Тип"));
    setHeaderData(ColConnectedIds, Qt::Horizontal, QStringLiteral("Связи"));
    setHeaderData(ColTypeCount, Qt::Horizontal, QStringLiteral("Количество"));
}

bool ShapeTableModel::isValid() const
{
    return valid_;
}

bool ShapeTableModel::fetchAllRows()
{
    if (!select()) {
        return false;
    }
    while (canFetchMore()) {
        fetchMore();
    }
    return true;
}

QVector<ShapeRecord> ShapeTableModel::allRecords() const
{
    QVector<ShapeRecord> records;
    const int count = rowCount();
    records.reserve(count);

    for (int row = 0; row < count; ++row) {
        const QSqlRecord rec = record(row);
        ShapeRecord item;
        item.id = rec.value(ColId).toInt();
        item.type = rec.value(ColType).toString();

        bool ok = false;
        item.connectedIds = Database::parseConnectedIds(rec.value(ColConnectedIds).toString(), &ok);
        if (!ok) {
            qWarning() << "Malformed connected_ids for shape" << item.id
                       << ":" << rec.value(ColConnectedIds).toString();
        }

        item.typeCount = rec.value(ColTypeCount).toInt();
        item.x = rec.value(ColX).toDouble();
        item.y = rec.value(ColY).toDouble();
        item.size = rec.value(ColSize).toDouble();
        item.vertexCount = rec.value(ColVertexCount).toInt();
        records.append(item);
    }

    return records;
}

Qt::ItemFlags ShapeTableModel::flags(const QModelIndex &index) const
{
    return QSqlTableModel::flags(index) & ~Qt::ItemIsEditable;
}

bool ShapeTableModel::setData(const QModelIndex &, const QVariant &, int)
{
    return false;
}

QVariant ShapeTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return {};
    }

    if (index.column() == ColType && role == Qt::DisplayRole) {
        const QString dbType = QSqlTableModel::data(index, Qt::EditRole).toString();
        return localizedTypeName(dbType);
    }

    if (index.column() == ColTypeCount && role == Qt::ToolTipRole) {
        const int count = QSqlTableModel::data(index, Qt::EditRole).toInt();
        return QStringLiteral("Количество фигур типа: %1").arg(count);
    }

    return QSqlTableModel::data(index, role);
}

QString ShapeTableModel::localizedTypeName(const QString &dbType)
{
    if (dbType == QStringLiteral("ellipse")) {
        return QStringLiteral("Эллипс");
    }
    if (dbType == QStringLiteral("rect")) {
        return QStringLiteral("Прямоугольник");
    }
    if (dbType == QStringLiteral("polygon")) {
        return QStringLiteral("Многоугольник");
    }
    return dbType;
}

bool ShapeTableModel::verifyColumns() const
{
    if (primaryKey().isEmpty()) {
        return false;
    }

    return fieldIndex(QStringLiteral("id")) == ColId
        && fieldIndex(QStringLiteral("type")) == ColType
        && fieldIndex(QStringLiteral("connected_ids")) == ColConnectedIds
        && fieldIndex(QStringLiteral("type_count")) == ColTypeCount
        && fieldIndex(QStringLiteral("x")) == ColX
        && fieldIndex(QStringLiteral("y")) == ColY
        && fieldIndex(QStringLiteral("size")) == ColSize
        && fieldIndex(QStringLiteral("vertex_count")) == ColVertexCount;
}
