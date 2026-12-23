#ifndef REPORTWIDGET_H
#define REPORTWIDGET_H

#include <QWidget>
#include <QSqlQueryModel>
#include <QChartView>

QT_BEGIN_NAMESPACE
namespace Ui {
class ReportWidget;
}
QT_END_NAMESPACE

class ReportWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ReportWidget(QWidget *parent = nullptr);
    ~ReportWidget();

private slots:
    void on_btnReport_clicked();

private:
    Ui::ReportWidget *ui;
    QSqlQueryModel *topModel;
    QChartView *chartView;
};

#endif // REPORTWIDGET_H
