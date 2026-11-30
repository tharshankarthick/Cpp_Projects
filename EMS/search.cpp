#include "search.h"
#include "ui_search.h"

#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QCoreApplication>

Search::Search(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Search)
{
    ui->setupUi(this);
    connect(ui->pushButton, &QPushButton::clicked, this, &Search::onPushButtonClicked);

    this->setWindowTitle("Employee Management System (Search)");
}

Search::~Search()
{
    delete ui;
}

void Search::onPushButtonClicked()
{
    ui->tableWidget->setRowCount(0);

    ui->tableWidget->setColumnCount(8);
    ui->tableWidget->setHorizontalHeaderLabels({"Emp_ID","Name","Department","Salary","Age","Address","Phone","Work Experience"});

    QString searchID = ui->lineEdit1->text();
    QString searchName = ui->lineEdit2->text();
    QString searchRole = ui->lineEdit3->text();
    QString searchPhone = ui->lineEdit4->text();

    if (!searchID.isEmpty() || !searchName.isEmpty() || !searchRole.isEmpty() || !searchPhone.isEmpty())
    {
        QFile file(QCoreApplication::applicationDirPath() + "/employee.csv");

        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            QMessageBox::warning(this, "Error", "File not found!");
            return;
        }

        QTextStream in(&file);

        bool found = false;

        in.readLine();

        while (!in.atEnd())
        {
            QString line = in.readLine();

            QStringList data = line.split(",");

            if (data.size() < 8)
                continue;

            if (data[0] == searchID || data[1] == searchName || data[2] == searchRole || data[6] == searchPhone)
            {

                int row = ui->tableWidget->rowCount();
                ui->tableWidget->insertRow(row);

                ui->tableWidget->setItem(row, 0, new QTableWidgetItem(data[0]));
                ui->tableWidget->setItem(row, 1, new QTableWidgetItem(data[1]));
                ui->tableWidget->setItem(row, 2, new QTableWidgetItem(data[2]));
                ui->tableWidget->setItem(row, 3, new QTableWidgetItem(data[3]));
                ui->tableWidget->setItem(row, 4, new QTableWidgetItem(data[4]));
                ui->tableWidget->setItem(row, 5, new QTableWidgetItem(data[5]));
                ui->tableWidget->setItem(row, 6, new QTableWidgetItem(data[6]));
                ui->tableWidget->setItem(row, 7, new QTableWidgetItem(data[7]));
                found = true;
            }
        }

        file.close();

        if (!found)
        {
            QMessageBox::information(this, "Not Found",
                                     "Employee ID not found!");

            ui->lineEdit1->clear();
            ui->lineEdit2->clear();
            ui->lineEdit3->clear();
            ui->lineEdit4->clear();
        }
    }


}

