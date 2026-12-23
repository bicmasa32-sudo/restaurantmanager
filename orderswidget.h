#ifndef ORDERSWIDGET_H
#define ORDERSWIDGET_H

#include <QWidget>
#include <QSqlQueryModel>

QT_BEGIN_NAMESPACE
namespace Ui {
class OrdersWidget;
}
QT_END_NAMESPACE

class OrdersWidget : public QWidget
{
    Q_OBJECT

public:
    explicit OrdersWidget(QWidget *parent = nullptr);
    ~OrdersWidget();

    void refresh();   // перечитать данные из базы

private slots:
    void on_btnOrderNew_clicked();
    void on_btnItemAdd_clicked();
    void on_btnItemDelete_clicked();
    void on_btnOrderPay_clicked();
    void on_btnOrderCancel_clicked();
    void showOrderItems();

private:
    void loadOrders();
    void loadCombos();

    Ui::OrdersWidget *ui;
    QSqlQueryModel *ordersModel;
    QSqlQueryModel *itemsModel;
};

#endif // ORDERSWIDGET_H
