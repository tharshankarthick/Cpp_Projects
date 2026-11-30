#include "add.h"
#include "ui_add.h"

#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QCoreApplication>

add::add(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::add)
{
    ui->setupUi(this);

    QFile file(QCoreApplication::applicationDirPath() + "/employee.csv");
    if (file.open(QIODevice::Append | QIODevice::Text))
    {
        if (file.size() == 0)
        {
            QTextStream out(&file);

            out << "Emp_ID,Name,Department,Salary,Age,Address,Phone Number,Work Experience\n";
        }

        file.close();
    }

    connect(ui->pushButton, &QPushButton::clicked, this, &add::onPushButtonClicked);
    this->setWindowTitle("Employee Management System(Add)");
}

add::~add()
{
    delete ui;
}

void add::onPushButtonClicked()
{
    QString Emp_ID = ui->lineEdit1->text();
    QString Name = ui->lineEdit2->text();
    QString dept = ui->lineEdit3->text();
    QString salary = ui->lineEdit4->text();
    QString age = ui->lineEdit5->text();
    QString address = ui->lineEdit6->text();
    QString phone = ui->lineEdit7->text();
    QString experience = ui->lineEdit8->text();

    QFile file(QCoreApplication::applicationDirPath() + "/employee.csv");

    if (file.open(QIODevice::Append | QIODevice::Text))
    {
        QTextStream out(&file);

        out << Emp_ID << ","
            << Name << ","
            << dept << ","
            << salary << ","
            << age << ","
            << address << ","
            << phone << ","
            << experience << "\n";

        file.close();

        QMessageBox::information(this, "Success", "Employee saved successfully!");

        ui->lineEdit1->clear();
        ui->lineEdit2->clear();
        ui->lineEdit3->clear();
        ui->lineEdit4->clear();
        ui->lineEdit5->clear();
        ui->lineEdit6->clear();
        ui->lineEdit7->clear();
        ui->lineEdit8->clear();
    }
    else
    {
        QMessageBox::warning(this, "Error", file.errorString());
    }

}

