#include "menuwidget.h"
#include "ui_menuwidget.h"
#include "tableutils.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>

MenuWidget::MenuWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MenuWidget)
{
    ui->setupUi(this);

    dishesModel = new QSqlQueryModel(this);
    ui->tableDishes->setModel(dishesModel);
    ui->tableDishes->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableDishes->setSelectionMode(QAbstractItemView::SingleSelection);

    recipeModel = new QSqlQueryModel(this);
    ui->tableRecipe->setModel(recipeModel);
    ui->tableRecipe->setSelectionBehavior(QAbstractItemView::SelectRows);

    loadDishes();
    loadCombos();

    connect(ui->tableDishes->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MenuWidget::showRecipe);
}

MenuWidget::~MenuWidget()
{
    delete ui;
}

void MenuWidget::refresh()
{
    loadDishes();
    loadCombos();
}

void MenuWidget::loadCombos()
{
    ui->comboIngredient->clear();
    QSqlQuery q("SELECT id, name, unit FROM ingredients ORDER BY name");
    while (q.next())
        ui->comboIngredient->addItem(q.value(1).toString() + " (" + q.value(2).toString() + ")",
                                     q.value(0));

    QString category = ui->comboCategory->currentText();
    ui->comboCategory->clear();
    q.exec("SELECT DISTINCT category FROM dishes ORDER BY category");
    while (q.next())
        ui->comboCategory->addItem(q.value(0).toString());
    ui->comboCategory->setCurrentText(category);
}

void MenuWidget::loadDishes()
{
    dishesModel->setQuery(
        "SELECT id AS \"Код\", name AS \"Блюдо\", category AS \"Категория\", "
        "price AS \"Цена\", ROUND(cost, 2) AS \"Себестоимость\", "
        "ROUND(price - cost, 2) AS \"Прибыль с порции\", "
        "ROUND(cost / price * 100, 1) AS \"Фудкост, %\" "
        "FROM dish_cost ORDER BY category, name");
    if (dishesModel->lastError().isValid())
        QMessageBox::warning(this, "Ошибка", "Ошибка запроса блюд: " + dishesModel->lastError().text());
    ui->tableDishes->hideColumn(0);
    ui->tableDishes->resizeColumnsToContents();
    stretchColumn(ui->tableDishes, 1);
    showRecipe();
}

void MenuWidget::showRecipe()
{
    int dishId = selectedId(ui->tableDishes);
    QSqlQuery q;
    q.prepare("SELECT i.id, i.name AS \"Ингредиент\", r.quantity AS \"Расход на порцию\", "
              "i.unit AS \"Ед. изм.\", i.price AS \"Цена за ед.\", "
              "ROUND(r.quantity * i.price, 2) AS \"Стоимость\" "
              "FROM recipes r JOIN ingredients i ON i.id = r.ingredient_id "
              "WHERE r.dish_id = ? ORDER BY i.name");
    q.addBindValue(dishId);
    q.exec();
    recipeModel->setQuery(std::move(q));
    ui->tableRecipe->hideColumn(0);
    ui->tableRecipe->resizeColumnsToContents();
    stretchColumn(ui->tableRecipe, 1);

    if (dishId > 0) {
        int row = ui->tableDishes->currentIndex().row();
        ui->labelRecipe->setText("Технологическая карта: " + dishesModel->index(row, 1).data().toString()
                                 + ", себестоимость " + dishesModel->index(row, 4).data().toString() + " руб.");
        ui->spinDishPrice->setValue(dishesModel->index(row, 3).data().toDouble());
    } else {
        ui->labelRecipe->setText("Технологическая карта выбранного блюда:");
    }
}

void MenuWidget::on_btnDishAdd_clicked()
{
    QString name = ui->editDishName->text().trimmed();
    if (name.isEmpty() || ui->spinDishPrice->value() <= 0) {
        QMessageBox::warning(this, "Ошибка", "Введите название и цену блюда");
        return;
    }
    QSqlQuery q;
    q.prepare("INSERT INTO dishes(name, category, price) VALUES(?, ?, ?)");
    q.addBindValue(name);
    q.addBindValue(ui->comboCategory->currentText().trimmed());
    q.addBindValue(ui->spinDishPrice->value());
    if (!q.exec()) {
        QMessageBox::warning(this, "Ошибка", "Не удалось добавить блюдо:\n" + q.lastError().text());
        return;
    }
    ui->editDishName->clear();
    loadDishes();
    loadCombos();
}

void MenuWidget::on_btnDishPrice_clicked()
{
    int dishId = selectedId(ui->tableDishes);
    if (dishId < 0)
        return;
    QSqlQuery q;
    q.prepare("UPDATE dishes SET price = ? WHERE id = ?");
    q.addBindValue(ui->spinDishPrice->value());
    q.addBindValue(dishId);
    q.exec();
    loadDishes();
    loadCombos();
}

void MenuWidget::on_btnDishDelete_clicked()
{
    int dishId = selectedId(ui->tableDishes);
    if (dishId < 0)
        return;
    if (QMessageBox::question(this, "Удаление", "Удалить выбранное блюдо?") != QMessageBox::Yes)
        return;
    QSqlQuery q;
    q.prepare("DELETE FROM dishes WHERE id = ?");
    q.addBindValue(dishId);
    if (!q.exec())
        QMessageBox::warning(this, "Ошибка",
                             "Блюдо нельзя удалить, так как оно есть в заказах.\n" + q.lastError().text());
    loadDishes();
    loadCombos();
}

void MenuWidget::on_btnRecipeAdd_clicked()
{
    int dishId = selectedId(ui->tableDishes);
    if (dishId < 0) {
        QMessageBox::warning(this, "Ошибка", "Сначала выберите блюдо в таблице");
        return;
    }
    QSqlQuery q;
    q.prepare("INSERT INTO recipes(dish_id, ingredient_id, quantity) VALUES(?, ?, ?)");
    q.addBindValue(dishId);
    q.addBindValue(ui->comboIngredient->currentData());
    q.addBindValue(ui->spinQuantity->value());
    if (!q.exec())
        QMessageBox::warning(this, "Ошибка", "Этот ингредиент уже есть в техкарте");

    int row = ui->tableDishes->currentIndex().row();
    loadDishes();
    ui->tableDishes->selectRow(row);
}

void MenuWidget::on_btnRecipeDelete_clicked()
{
    int dishId = selectedId(ui->tableDishes);
    int ingredientId = selectedId(ui->tableRecipe);
    if (dishId < 0 || ingredientId < 0)
        return;
    QSqlQuery q;
    q.prepare("DELETE FROM recipes WHERE dish_id = ? AND ingredient_id = ?");
    q.addBindValue(dishId);
    q.addBindValue(ingredientId);
    q.exec();

    int row = ui->tableDishes->currentIndex().row();
    loadDishes();
    ui->tableDishes->selectRow(row);
}
