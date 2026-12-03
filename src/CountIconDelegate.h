#pragma once

#include <QStyledItemDelegate>

class CountIconDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit CountIconDelegate(QObject *parent = nullptr);

    void paint(QPainter *painter,
               const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;

    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override;
};
