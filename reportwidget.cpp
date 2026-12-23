#include "reportwidget.h"
#include "ui_reportwidget.h"
#include "tableutils.h"

#include <QSqlQuery>
#include <QDate>
#include <QChart>
#include <QBarSet>
#include <QBarSeries>
#include <QBarCategoryAxis>
#include <QValueAxis>

ReportWidget::ReportWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::ReportWidget)
{
    ui->setupUi(this);

    topModel = new QSqlQueryModel(this);
    ui->tableTop->setModel(topModel);
    ui->dateFrom->setDate(QDate::currentDate().addDays(-30));
    ui->dateTo->setDate(QDate::currentDate());

    chartView = new QChartView(this);
    chartView->setMinimumWidth(500);
    chartView->setRenderHint(QPainter::Antialiasing);
    ui->layoutChart->addWidget(chartView);
}

ReportWidget::~ReportWidget()
{
    delete ui;
}

void ReportWidget::on_btnReport_clicked()
{
    QDate from = ui->dateFrom->date();
    QDate to = ui->dateTo->date();

    // Итоговые показатели за период (только оплаченные заказы)
    QSqlQuery q;
    q.prepare("SELECT COUNT(DISTINCT o.id), "
              "COALESCE(SUM(oi.qty * oi.price), 0), "
              "COALESCE(SUM(oi.qty * dc.cost), 0) "
              "FROM orders o "
              "JOIN order_items oi ON oi.order_id = o.id "
              "JOIN dish_cost dc ON dc.id = oi.dish_id "
              "WHERE o.status = 'оплачен' AND o.created_at::date BETWEEN ? AND ?");
    q.addBindValue(from);
    q.addBindValue(to);
    q.exec();
    q.next();
    int count = q.value(0).toInt();
    double revenue = q.value(1).toDouble();
    double cost = q.value(2).toDouble();
    double profit = revenue - cost;
    double avgCheck = count > 0 ? revenue / count : 0;

    ui->labelSummary->setText(
        "Заказов: " + QString::number(count) +
        "     Выручка: " + QString::number(revenue, 'f', 2) + " руб." +
        "     Себестоимость: " + QString::number(cost, 'f', 2) + " руб." +
        "     Прибыль: " + QString::number(profit, 'f', 2) + " руб." +
        "     Средний чек: " + QString::number(avgCheck, 'f', 2) + " руб.");

    // Самые продаваемые блюда
    QSqlQuery top;
    top.prepare("SELECT d.name AS \"Блюдо\", SUM(oi.qty) AS \"Продано, шт\", "
                "SUM(oi.qty * oi.price) AS \"Выручка\" "
                "FROM orders o "
                "JOIN order_items oi ON oi.order_id = o.id "
                "JOIN dishes d ON d.id = oi.dish_id "
                "WHERE o.status = 'оплачен' AND o.created_at::date BETWEEN ? AND ? "
                "GROUP BY d.name ORDER BY 3 DESC");
    top.addBindValue(from);
    top.addBindValue(to);
    top.exec();
    topModel->setQuery(std::move(top));
    ui->tableTop->resizeColumnsToContents();
    stretchColumn(ui->tableTop, 0);

    // Диаграмма выручки по дням
    QSqlQuery days;
    days.prepare("SELECT TO_CHAR(o.created_at, 'DD'), SUM(oi.qty * oi.price) "
                 "FROM orders o JOIN order_items oi ON oi.order_id = o.id "
                 "WHERE o.status = 'оплачен' AND o.created_at::date BETWEEN ? AND ? "
                 "GROUP BY o.created_at::date, 1 ORDER BY o.created_at::date");
    days.addBindValue(from);
    days.addBindValue(to);
    days.exec();

    QBarSet *set = new QBarSet("Выручка, руб.");
    QStringList categories;
    double maxValue = 0;
    while (days.next()) {
        categories << days.value(0).toString();
        *set << days.value(1).toDouble();
        maxValue = qMax(maxValue, days.value(1).toDouble());
    }

    QBarSeries *series = new QBarSeries();
    series->append(set);

    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle("Выручка по дням, руб.");
    chart->legend()->hide();

    QBarCategoryAxis *axisX = new QBarCategoryAxis();
    axisX->append(categories);
    QFont font = axisX->labelsFont();
    font.setPointSize(7);
    axisX->setLabelsFont(font);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    QValueAxis *axisY = new QValueAxis();
    if (maxValue <= 0)          // за период нет продаж — шкала по умолчанию
        maxValue = 1000;
    axisY->setRange(0, maxValue * 1.1);
    axisY->setLabelFormat("%.0f");
    axisY->applyNiceNumbers();
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    QChart *oldChart = chartView->chart();
    chartView->setChart(chart);
    delete oldChart;
}
