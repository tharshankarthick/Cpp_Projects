#pragma once
#include <QDialog>
#include <QString>

class QComboBox;
class QLineEdit;
class QTextEdit;

class CaseDialog : public QDialog {
    Q_OBJECT
public:
    explicit CaseDialog(QWidget *parent = nullptr,
                        const QString &dialogTitle = "New Investigation Case",
                        bool showStatus = false);

    void setValues(const QString &title,
                   const QString &investigator,
                   const QString &description,
                   const QString &status = "open",
                   const QString &caseCode = {});

    QString caseTitle() const;
    QString investigator() const;
    QString description() const;
    QString status() const;

private:
    QLineEdit *m_title = nullptr;
    QLineEdit *m_investigator = nullptr;
    QTextEdit *m_description = nullptr;
    QComboBox *m_status = nullptr;
};
