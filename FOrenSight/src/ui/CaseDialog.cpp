#include "ui/CaseDialog.h"
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>

CaseDialog::CaseDialog(QWidget *parent, const QString &dialogTitle, bool showStatus)
    : QDialog(parent)
{
    setWindowTitle(dialogTitle);
    setMinimumWidth(460);
    setModal(true);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 22, 24, 20);
    root->setSpacing(14);

    auto *heading = new QLabel(dialogTitle);
    heading->setObjectName("pageTitle");
    root->addWidget(heading);

    auto *sub = new QLabel("Provide accurate case identification details. Case IDs are generated automatically.");
    sub->setObjectName("muted");
    sub->setWordWrap(true);
    root->addWidget(sub);

    auto *form = new QFormLayout;
    form->setSpacing(10);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    m_title = new QLineEdit;
    m_title->setPlaceholderText("e.g., Workstation USB Exfiltration Review");
    m_investigator = new QLineEdit;
    m_investigator->setPlaceholderText("e.g., J. Doe");
    m_description = new QTextEdit;
    m_description->setPlaceholderText("Scope, authorization notes, or initial case summary...");
    m_description->setMinimumHeight(90);

    form->addRow("Case Title *", m_title);
    form->addRow("Investigator *", m_investigator);
    form->addRow("Description", m_description);

    if (showStatus) {
        m_status = new QComboBox;
        m_status->addItem("open");
        m_status->addItem("closed");
        form->addRow("Status", m_status);
    }

    root->addLayout(form);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    auto *cancel = new QPushButton("Cancel");
    auto *save = new QPushButton(showStatus ? "Save Changes" : "Create Case");
    save->setObjectName("primary");
    save->setDefault(true);
    buttons->addWidget(cancel);
    buttons->addWidget(save);
    root->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, [this] {
        if (m_title->text().trimmed().isEmpty()) {
            QMessageBox::warning(this, "Validation", "Please enter a case title.");
            m_title->setFocus();
            return;
        }
        if (m_investigator->text().trimmed().isEmpty()) {
            QMessageBox::warning(this, "Validation", "Please enter an investigator name.");
            m_investigator->setFocus();
            return;
        }
        accept();
    });
}

void CaseDialog::setValues(const QString &title, const QString &investigator,
                           const QString &description, const QString &status,
                           const QString &caseCode)
{
    m_title->setText(title);
    m_investigator->setText(investigator);
    m_description->setPlainText(description);
    if (m_status) {
        const int idx = m_status->findText(status);
        if (idx >= 0) m_status->setCurrentIndex(idx);
    }
    if (!caseCode.isEmpty()) setWindowTitle(windowTitle() + " (" + caseCode + ")");
}

QString CaseDialog::caseTitle() const { return m_title->text().trimmed(); }
QString CaseDialog::investigator() const { return m_investigator->text().trimmed(); }
QString CaseDialog::description() const { return m_description->toPlainText().trimmed(); }
QString CaseDialog::status() const { return m_status ? m_status->currentText() : QStringLiteral("open"); }
