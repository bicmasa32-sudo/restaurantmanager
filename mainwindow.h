#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSqlTableModel>

class MenuWidget;
class OrdersWidget;
class ReportWidget;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // Склад
    void on_btnIngAdd_clicked();
    void on_btnIngDelete_clicked();
    void on_btnIngSave_clicked();
    void on_checkLowStock_toggled(bool checked);

    void on_tabWidget_currentChanged(int index);

private:
    Ui::MainWindow *ui;
    QSqlTableModel *ingredientsModel;

    // Вкладки, вынесенные в отдельные виджеты
    MenuWidget *menuWidget;
    OrdersWidget *ordersWidget;
    ReportWidget *reportWidget;
};
#endif // MAINWINDOW_H
