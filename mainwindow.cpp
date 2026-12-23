#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "tableutils.h"
#include "menuwidget.h"
#include "orderswidget.h"
#include "reportwidget.h"

#include <QSqlError>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // ---------- Склад: таблица ingredients редактируется прямо в окне ----------
    ingredientsModel = new QSqlTableModel(this);
    ingredientsModel->setTable("ingredients");
    ingredientsModel->setEditStrategy(QSqlTableModel::OnManualSubmit);
    ingredientsModel->setSort(1, Qt::AscendingOrder);
    if (!ingredientsModel->select())
        QMessageBox::warning(this, "Ошибка", "Не удалось прочитать таблицу ingredients:\n"
                             + ingredientsModel->lastError().text());
    ingredientsModel->setHeaderData(0, Qt::Horizontal, "Код");
    ingredientsModel->setHeaderData(1, Qt::Horizontal, "Ингредиент");
    ingredientsModel->setHeaderData(2, Qt::Horizontal, "Ед. изм.");
    ingredientsModel->setHeaderData(3, Qt::Horizontal, "Цена за ед.");
    ingredientsModel->setHeaderData(4, Qt::Horizontal, "Остаток");
    ingredientsModel->setHeaderData(5, Qt::Horizontal, "Мин. остаток");
    ui->tableIngredients->setModel(ingredientsModel);
    ui->tableIngredients->hideColumn(0);
    ui->tableIngredients->resizeColumnsToContents();
    stretchColumn(ui->tableIngredients, 1);

    // ---------- Остальные вкладки: отдельные виджеты ----------
    menuWidget = new MenuWidget(this);
    ordersWidget = new OrdersWidget(this);
    reportWidget = new ReportWidget(this);
    ui->tabWidget->addTab(menuWidget, "Меню и себестоимость");
    ui->tabWidget->addTab(ordersWidget, "Заказы");
    ui->tabWidget->addTab(reportWidget, "Аналитика");

    ui->statusbar->showMessage("Подключено к базе данных restaurant (PostgreSQL)");
}

MainWindow::~MainWindow()
{
    delete ui;
}

// При переключении вкладки обновляем данные
void MainWindow::on_tabWidget_currentChanged(int index)
{
    if (index == 0) ingredientsModel->select();
    if (index == 1) menuWidget->refresh();
    if (index == 2) ordersWidget->refresh();
}

// =====================================================================
//                               СКЛАД
// =====================================================================

void MainWindow::on_btnIngAdd_clicked()
{
    int row = ingredientsModel->rowCount();
    ingredientsModel->insertRow(row);
    ui->tableIngredients->setCurrentIndex(ingredientsModel->index(row, 1));
    ui->tableIngredients->edit(ingredientsModel->index(row, 1));
}

void MainWindow::on_btnIngDelete_clicked()
{
    int row = ui->tableIngredients->currentIndex().row();
    if (row < 0)
        return;
    if (QMessageBox::question(this, "Удаление", "Удалить выбранный ингредиент?") == QMessageBox::Yes)
        ingredientsModel->removeRow(row);
}

void MainWindow::on_btnIngSave_clicked()
{
    if (ingredientsModel->submitAll()) {
        QMessageBox::information(this, "Склад", "Изменения сохранены");
    } else {
        QMessageBox::warning(this, "Ошибка", "Не удалось сохранить:\n" + ingredientsModel->lastError().text());
        ingredientsModel->revertAll();
    }
}

void MainWindow::on_checkLowStock_toggled(bool checked)
{
    if (checked)
        ingredientsModel->setFilter("stock <= min_stock");
    else
        ingredientsModel->setFilter("");
    ingredientsModel->select();
}
