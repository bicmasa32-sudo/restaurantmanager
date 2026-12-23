#include "orderswidget.h"
#include "ui_orderswidget.h"
#include "tableutils.h"

#include <QSqlQuery>
#include <QSqlDatabase>
#include <QMessageBox>

OrdersWidget::OrdersWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::OrdersWidget)
{
    ui->setupUi(this);

    ordersModel = new QSqlQueryModel(this);
    ui->tableOrders->setModel(ordersModel);
    ui->tableOrders->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableOrders->setSelectionMode(QAbstractItemView::SingleSelection);

    itemsModel = new QSqlQueryModel(this);
    ui->tableItems->setModel(itemsModel);
    ui->tableItems->setSelectionBehavior(QAbstractItemView::SelectRows);

    loadOrders();
    loadCombos();

    connect(ui->tableOrders->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &OrdersWidget::showOrderItems);
}

OrdersWidget::~OrdersWidget()
{
    delete ui;
}

// Вызывается главным окном при переходе на вкладку
void OrdersWidget::refresh()
{
    loadOrders();
    loadCombos();
}

void OrdersWidget::loadCombos()
{
    ui->comboDish->clear();
    QSqlQuery q("SELECT id, name, price FROM dishes ORDER BY category, name");
    while (q.next())
        ui->comboDish->addItem(q.value(1).toString() + " - " + q.value(2).toString() + " руб.",
                               q.value(0));
}

void OrdersWidget::loadOrders()
{
    ordersModel->setQuery(
        "SELECT o.id AS \"Номер\", TO_CHAR(o.created_at, 'DD.MM.YYYY HH24:MI') AS \"Дата и время\", "
        "o.table_no AS \"Стол\", o.status AS \"Статус\", "
        "COALESCE(SUM(oi.qty * oi.price), 0) AS \"Сумма\" "
        "FROM orders o LEFT JOIN order_items oi ON oi.order_id = o.id "
        "GROUP BY o.id ORDER BY o.created_at DESC");
    ui->tableOrders->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    showOrderItems();
}

void OrdersWidget::showOrderItems()
{
    int orderId = selectedId(ui->tableOrders);
    QSqlQuery q;
    q.prepare("SELECT oi.id, d.name AS \"Блюдо\", oi.price AS \"Цена\", oi.qty AS \"Количество\", "
              "oi.qty * oi.price AS \"Сумма\" "
              "FROM order_items oi JOIN dishes d ON d.id = oi.dish_id "
              "WHERE oi.order_id = ? ORDER BY oi.id");
    q.addBindValue(orderId);
    q.exec();
    itemsModel->setQuery(std::move(q));
    ui->tableItems->hideColumn(0);
    stretchColumn(ui->tableItems, 1);

    double total = 0;
    for (int i = 0; i < itemsModel->rowCount(); i++)
        total += itemsModel->index(i, 4).data().toDouble();
    ui->labelOrderTotal->setText("Итого: " + QString::number(total, 'f', 2) + " руб.");
}

void OrdersWidget::on_btnOrderNew_clicked()
{
    QSqlQuery q;
    q.prepare("INSERT INTO orders(table_no) VALUES(?)");
    q.addBindValue(ui->spinTable->value());
    q.exec();
    loadOrders();
    ui->tableOrders->selectRow(0);   // новый заказ — первый в списке
}

// Возвращает статус выбранного заказа
static QString orderStatus(QSqlQueryModel *model, int row)
{
    return model->index(row, 3).data().toString();
}

void OrdersWidget::on_btnItemAdd_clicked()
{
    int orderId = selectedId(ui->tableOrders);
    int row = ui->tableOrders->currentIndex().row();
    if (orderId < 0 || orderStatus(ordersModel, row) != "открыт") {
        QMessageBox::warning(this, "Ошибка", "Выберите открытый заказ");
        return;
    }
    QSqlQuery q;
    q.prepare("INSERT INTO order_items(order_id, dish_id, qty, price) "
              "VALUES (?, ?, ?, (SELECT price FROM dishes WHERE id = ?))");
    q.addBindValue(orderId);
    q.addBindValue(ui->comboDish->currentData());
    q.addBindValue(ui->spinQty->value());
    q.addBindValue(ui->comboDish->currentData());
    q.exec();
    loadOrders();
    ui->tableOrders->selectRow(row);
}

void OrdersWidget::on_btnItemDelete_clicked()
{
    int row = ui->tableOrders->currentIndex().row();
    int itemId = selectedId(ui->tableItems);
    if (itemId < 0 || orderStatus(ordersModel, row) != "открыт")
        return;
    QSqlQuery q;
    q.prepare("DELETE FROM order_items WHERE id = ?");
    q.addBindValue(itemId);
    q.exec();
    loadOrders();
    ui->tableOrders->selectRow(row);
}

void OrdersWidget::on_btnOrderPay_clicked()
{
    int orderId = selectedId(ui->tableOrders);
    int row = ui->tableOrders->currentIndex().row();
    if (orderId < 0 || orderStatus(ordersModel, row) != "открыт") {
        QMessageBox::warning(this, "Ошибка", "Выберите открытый заказ");
        return;
    }
    if (itemsModel->rowCount() == 0) {
        QMessageBox::warning(this, "Ошибка", "В заказе нет блюд");
        return;
    }

    // Проверяем, хватает ли ингредиентов на складе
    QSqlQuery check;
    check.prepare("SELECT i.name, SUM(oi.qty * r.quantity) AS need, i.stock, i.unit "
                  "FROM order_items oi "
                  "JOIN recipes r ON r.dish_id = oi.dish_id "
                  "JOIN ingredients i ON i.id = r.ingredient_id "
                  "WHERE oi.order_id = ? "
                  "GROUP BY i.id, i.name, i.stock, i.unit "
                  "HAVING SUM(oi.qty * r.quantity) > i.stock");
    check.addBindValue(orderId);
    check.exec();
    QString shortage;
    while (check.next())
        shortage += check.value(0).toString() + ": нужно " + check.value(1).toString() + " "
                    + check.value(3).toString() + ", на складе " + check.value(2).toString() + "\n";
    if (!shortage.isEmpty()) {
        QMessageBox::warning(this, "Не хватает ингредиентов",
                             "Заказ нельзя оплатить, на складе не хватает:\n\n" + shortage);
        return;
    }

    // Списываем ингредиенты и меняем статус заказа
    QSqlDatabase::database().transaction();
    QSqlQuery q;
    q.prepare("UPDATE ingredients i SET stock = i.stock - t.need "
              "FROM (SELECT r.ingredient_id, SUM(oi.qty * r.quantity) AS need "
              "      FROM order_items oi JOIN recipes r ON r.dish_id = oi.dish_id "
              "      WHERE oi.order_id = ? GROUP BY r.ingredient_id) t "
              "WHERE i.id = t.ingredient_id");
    q.addBindValue(orderId);
    q.exec();
    q.prepare("UPDATE orders SET status = 'оплачен' WHERE id = ?");
    q.addBindValue(orderId);
    q.exec();
    QSqlDatabase::database().commit();

    loadOrders();
    ui->tableOrders->selectRow(row);
    QMessageBox::information(this, "Оплата", "Заказ оплачен, ингредиенты списаны со склада");
}

void OrdersWidget::on_btnOrderCancel_clicked()
{
    int orderId = selectedId(ui->tableOrders);
    int row = ui->tableOrders->currentIndex().row();
    if (orderId < 0 || orderStatus(ordersModel, row) != "открыт")
        return;
    if (QMessageBox::question(this, "Отмена", "Отменить выбранный заказ?") != QMessageBox::Yes)
        return;
    QSqlQuery q;
    q.prepare("UPDATE orders SET status = 'отменён' WHERE id = ?");
    q.addBindValue(orderId);
    q.exec();
    loadOrders();
    ui->tableOrders->selectRow(row);
}
