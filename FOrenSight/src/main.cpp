#include "database/Database.h"
#include "ui/MainWindow.h"
#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QStandardPaths>
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("ForenSight");
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    QString error;
    if (!Database::open(dir + "/forensight.db", &error)) {
        QMessageBox::critical(nullptr, "Database error", error);
        return 1;
    }
    MainWindow window(dir + "/evidence");
    window.show();
    return app.exec();
}
