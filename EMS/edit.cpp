#include "edit.h"
#include "ui_edit.h"

#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QCoreApplication>

edit::edit(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::edit)
{
    ui->setupUi(this);
    connect(ui->pushButton, &QPushButton::clicked, this, &edit::onPushButtonClicked);
    this->setWindowTitle("Employee Management System(Edit)");
}

edit::~edit()
{
    delete ui;
}

void edit::onPushButtonClicked()
{
    QString id = ui->lineEdit1->text();
    QString name = ui->lineEdit2->text();
    QString role = ui->lineEdit3->text();
    QString sal = ui->lineEdit4->text();
    QString age = ui->lineEdit5->text();
    QString address = ui->lineEdit6->text();
    QString phone = ui->lineEdit7->text();
    QString exp = ui->lineEdit8->text();

    if (id.isEmpty())
    {
        QMessageBox::warning(this, "Error",
                             "Enter Employee ID!");
        return;
    }

    QFile file(QCoreApplication::applicationDirPath()
               + "/employee.csv");

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QMessageBox::warning(this, "Error",
                             "Cannot open employee.csv");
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

        if (data.size() < 8)
            continue;

        if (data[0] == id)
        {

            QStringList updatedData;

            updatedData << id;

            updatedData << (name.isEmpty() ? data[1] : name);
            updatedData << (role.isEmpty() ? data[2] : role);
            updatedData << (sal.isEmpty() ? data[3] : sal);
            updatedData << (age.isEmpty() ? data[4] : age);
            updatedData << (address.isEmpty() ? data[5] : address);
            updatedData << (phone.isEmpty() ? data[6] : phone);
            updatedData << (exp.isEmpty() ? data[7] : exp);

            lines[i] = updatedData.join(",");

            found = true;
            break;
        }
    }

    if (!found)
    {
        QMessageBox::information(this, "Not Found",
                                 "Employee ID does not exist!");
        return;
    }

    if (!file.open(QIODevice::WriteOnly |
                   QIODevice::Text |
                   QIODevice::Truncate))
    {
        QMessageBox::warning(this, "Error",
                             "Cannot update employee.csv");
        return;
    }

    QTextStream out(&file);

    for (const QString &line : lines)
    {
            out << line << "\n";
    }

    file.close();

    QMessageBox::information(this, "Success",
                             "Employee details updated!");

}

