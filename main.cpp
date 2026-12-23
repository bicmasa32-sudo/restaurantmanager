#include "mainwindow.h"

#include <QApplication>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlError>
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QSqlDatabase db = QSqlDatabase::addDatabase("QPSQL");
    db.setHostName("localhost");
    db.setPort(5432);
    db.setDatabaseName("restaurant");
    db.setUserName("postgres");
    db.setPassword("lOKIJU77");
    if (!db.open()) {
        QMessageBox::critical(nullptr, "Ошибка", "Не удалось подключиться к базе данных:\n" + db.lastError().text());
        return -1;
    }
    MainWindow w;
    w.show();
    return a.exec();
}
