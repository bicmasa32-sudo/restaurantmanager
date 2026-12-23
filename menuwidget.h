#ifndef MENUWIDGET_H
#define MENUWIDGET_H

#include <QWidget>
#include <QSqlQueryModel>

QT_BEGIN_NAMESPACE
namespace Ui {
class MenuWidget;
}
QT_END_NAMESPACE

class MenuWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MenuWidget(QWidget *parent = nullptr);
    ~MenuWidget();

    void refresh();   // перечитать данные из базы

private slots:
    void on_btnDishAdd_clicked();
    void on_btnDishDelete_clicked();
    void on_btnDishPrice_clicked();
    void on_btnRecipeAdd_clicked();
    void on_btnRecipeDelete_clicked();
    void showRecipe();

private:
    void loadDishes();
    void loadCombos();

    Ui::MenuWidget *ui;
    QSqlQueryModel *dishesModel;
    QSqlQueryModel *recipeModel;
};

#endif // MENUWIDGET_H
