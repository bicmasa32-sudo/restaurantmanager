#ifndef TABLEUTILS_H
#define TABLEUTILS_H

#include <QTableView>
#include <QHeaderView>

// id из первого столбца выбранной строки таблицы (-1, если ничего не выбрано)
inline int selectedId(QTableView *table)
{
    QModelIndex index = table->currentIndex();
    if (!index.isValid())
        return -1;
    return table->model()->index(index.row(), 0).data().toInt();
}

// Растянуть столбец, если он есть (если запрос не выполнился, столбцов нет)
inline void stretchColumn(QTableView *table, int column)
{
    if (column < table->model()->columnCount())
        table->horizontalHeader()->setSectionResizeMode(column, QHeaderView::Stretch);
}

#endif // TABLEUTILS_H
