#pragma once

#include "Database.h"

#include <QSqlDatabase>
#include <QSqlTableModel>
#include <QString>
#include <QVector>

class ShapeTableModel : public QSqlTableModel
{
    Q_OBJECT

public:
    enum Column
    {
        ColId = 0,
        ColType,
        ColConnectedIds,
        ColTypeCount,
        ColX,
        ColY,
        ColSize,
        ColVertexCount
    };

    explicit ShapeTableModel(QObject *parent, const QSqlDatabase &db);

    bool isValid() const;
    bool fetchAllRows();
    QVector<ShapeRecord> allRecords() const;

    Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    static QString localizedTypeName(const QString &dbType);

private:
    bool verifyColumns() const;

    bool valid_ = false;
};
