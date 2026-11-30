#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "search.h"
#include "edit.h"
#include "add.h"

#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QCoreApplication>


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    connect(ui->pushButton_3, &QPushButton::clicked, this, &MainWindow::onPushButton_3Clicked);
    connect(ui->pushButton_5, &QPushButton::clicked, this, &MainWindow::onPushButton_5Clicked);
    connect(ui->pushButton_4, &QPushButton::clicked, this, &MainWindow::onPushButton_4Clicked);
    connect(ui->pushButton_2, &QPushButton::clicked, this, &MainWindow::onPushButton_2Clicked);
    connect(ui->pushButton, &QPushButton::clicked, this, &MainWindow::onPushButtonClicked);

    this->setWindowTitle("Employee Management System");
}

MainWindow::~MainWindow()
{

}

void MainWindow::onPushButtonClicked()
{
    add add;
    add.setModal(true);
    add.exec();
}


void MainWindow::onPushButton_2Clicked()
{
    Search search;
    search.setModal(true);
    search.exec();

}


void MainWindow::onPushButton_4Clicked()
{
    edit edit;
    edit.setModal(true);
    edit.exec();

}


void MainWindow::onPushButton_5Clicked()
{
    ui->tableWidget->setRowCount(0);
    ui->tableWidget->setColumnCount(8);
    ui->tableWidget->setHorizontalHeaderLabels({"Emp_ID","Name","Department","Salary","Age","Address","Phone","Work Experience"});

    QFile file(QCoreApplication::applicationDirPath() + "/employee.csv");

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QMessageBox::warning(this, "Error", "File not found!");
        return;
    }

    QTextStream in(&file);

    in.readLine();

    while (!in.atEnd())
    {
        QString line = in.readLine();

        QStringList data = line.split(",");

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
    }

    file.close();
}


void MainWindow::onPushButton_3Clicked()
{
    int row = ui->tableWidget->currentRow();

    if (row < 0)
    {
        QMessageBox::warning(this, "Error",
                             "Please select an employee!");
        return;
    }

    QString id = ui->tableWidget->item(row, 0)->text();

    QMessageBox::StandardButton reply;

    reply = QMessageBox::question(
        this,
        "Confirm Delete",
        "Are you sure you want to delete Employee ID: " + id + "?",
        QMessageBox::Yes | QMessageBox::No
        );

    if (reply == QMessageBox::No)
        return;

    QFile file(QCoreApplication::applicationDirPath()
               + "/employee.csv");

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QMessageBox::warning(this, "Error", "Cannot open CSV file!");
        return;
    }

    QStringList lines;
    QTextStream in(&file);

    while (!in.atEnd())
    {
        lines.append(in.readLine());
    }

    file.close();

    bool found = false;

    for (int i = 1; i < lines.size(); i++)
    {
        QStringList data = lines[i].split(",");

        if (data.size() >= 8 && data[0] == id)
        {
            lines.removeAt(i);
            found = true;
            break;
        }
    }

    if (!found)
    {
        QMessageBox::warning(this, "Error",
                             "Employee not found in CSV!");
        return;
    }

    if (!file.open(QIODevice::WriteOnly |
                   QIODevice::Text |
                   QIODevice::Truncate))
    {
        QMessageBox::warning(this, "Error",
                             "Cannot update CSV file!");
        return;
    }

    QTextStream out(&file);

    for (const QString &line : lines)
        {
            out << line << "\n";
        }

    file.close();

    ui->tableWidget->removeRow(row);

    QMessageBox::information(this, "Success",
                             "Employee deleted successfully!");
}




