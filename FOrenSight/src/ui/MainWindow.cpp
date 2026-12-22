#include "ui/MainWindow.h"
#include "ui/CaseDialog.h"
#include "core/Evidence.h"
#include "database/Database.h"
#include "reports/Report.h"
#include <QtWidgets>
#include <QMimeDatabase>
#include <QSqlQuery>
#include <QSqlQueryModel>

int MainWindow::caseId() const
{
    return m_cases ? m_cases->currentData().toInt() : 0;
}

int MainWindow::selectedEvidenceId() const
{
    if (!m_evidence) return 0;
    const QModelIndex i = m_evidence->currentIndex();
    return i.isValid() ? m_evidenceModel->index(i.row(), 7).data().toInt() : 0;
}

QString MainWindow::selected(int column) const
{
    if (!m_evidence) return {};
    const QModelIndex i = m_evidence->currentIndex();
    return i.isValid() ? m_evidenceModel->index(i.row(), column).data().toString() : QString();
}

void MainWindow::log(int id, const QString &eventType, const QString &event, int evidenceId)
{
    QString error;
    if (!Database::logEvent(id, eventType, event, evidenceId, &error))
        QMessageBox::warning(this, "Audit Log Failed", error);
}

void MainWindow::reloadCaseSelector(int selectId)
{
    const int keepId = (selectId > 0) ? selectId : caseId();
    const QSignalBlocker blocker(m_cases);
    m_cases->clear();
    const auto cases = Database::listCases();
    int restoreIdx = -1;
    for (int i = 0; i < cases.size(); ++i) {
        const auto &c = cases[i];
        const QString label = QString("%1  —  %2").arg(c.caseCode.isEmpty() ? QString("#%1").arg(c.id) : c.caseCode, c.title);
        m_cases->addItem(label, c.id);
        if (c.id == keepId) restoreIdx = i;
    }
    if (restoreIdx >= 0) m_cases->setCurrentIndex(restoreIdx);
    else if (m_cases->count() > 0) m_cases->setCurrentIndex(0);
    refresh();
}

void MainWindow::refresh()
{
    const QString keepCopy = selected(1);
    const int cid = caseId();

    auto loadForCase = [cid](QSqlQueryModel *model, const QString &sql) {
        QSqlQuery q;
        q.prepare(sql);
        q.addBindValue(cid);
        q.exec();
        model->setQuery(std::move(q));
    };

    loadForCase(m_evidenceModel,
                "SELECT original, copy, size, COALESCE(type,''), COALESCE(source,''), sha256, "
                "COALESCE((SELECT detail FROM analysis_results r WHERE r.evidence_id=evidence.id "
                "AND r.kind='verify' ORDER BY r.id DESC LIMIT 1),'Not verified') AS integrity, id "
                "FROM evidence WHERE case_id=? ORDER BY id DESC");
    m_evidenceModel->setHeaderData(0, Qt::Horizontal, "Original File");
    m_evidenceModel->setHeaderData(1, Qt::Horizontal, "Working Copy");
    m_evidenceModel->setHeaderData(2, Qt::Horizontal, "Size (Bytes)");
    m_evidenceModel->setHeaderData(3, Qt::Horizontal, "MIME Type");
    m_evidenceModel->setHeaderData(4, Qt::Horizontal, "Source");
    m_evidenceModel->setHeaderData(5, Qt::Horizontal, "SHA-256");
    m_evidenceModel->setHeaderData(6, Qt::Horizontal, "Integrity");
    m_evidenceModel->setHeaderData(7, Qt::Horizontal, "ID");
    if (m_evidence) {
        m_evidence->setColumnHidden(1, true); // keep copy path internal
        m_evidence->setColumnHidden(7, true); // keep id internal
    }

    loadForCase(m_timelineModel,
                "SELECT at AS 'Recorded (UTC)', COALESCE(event_type,'system') AS 'Category', "
                "event AS 'Event Description' FROM audit_logs WHERE case_id=? ORDER BY id DESC");

    m_caseModel->setQuery(
        "SELECT id AS 'ID', COALESCE(case_code,'') AS 'Case Code', title AS 'Title', "
        "investigator AS 'Investigator', created_at AS 'Created (UTC)', status AS 'Status' "
        "FROM cases ORDER BY id DESC");
    if (m_casesView) {
        m_casesView->setColumnHidden(0, true);
        m_casesView->resizeColumnsToContents();
    }
    if (m_recentCasesView) {
        m_recentCasesView->setColumnHidden(0, true);
        m_recentCasesView->resizeColumnsToContents();
    }

    const Database::DashboardStats st = Database::loadStats();
    const int vals[] = {st.totalCases, st.totalEvidence, st.totalAnalyses, st.totalChecks};
    const QString subs[] = {
        QString("%1 open").arg(st.openCases),
        QString("%1 verified match").arg(st.matchCount),
        "Metadata & EXIF runs",
        QString("%1 reports generated").arg(st.totalReports),
    };
    for (int i = 0; i < 4; ++i) {
        if (m_kpiValues[i]) m_kpiValues[i]->setText(QString::number(vals[i]));
        if (m_kpiSubs[i]) m_kpiSubs[i]->setText(subs[i]);
    }

    refreshExtras();

    for (int r = 0; !keepCopy.isEmpty() && r < m_evidenceModel->rowCount(); ++r) {
        if (m_evidenceModel->index(r, 1).data().toString() == keepCopy) {
            m_evidence->selectRow(r);
            break;
        }
    }
    updateEvidenceDetailPanel();
}

void MainWindow::newCase()
{
    CaseDialog dlg(this, "New Investigation Case", false);
    dlg.setValues({}, QSettings("ForenSight", "ForenSight").value("investigator").toString(), {});
    if (dlg.exec() != QDialog::Accepted) return;

    QString error;
    const int id = Database::createCase(dlg.caseTitle(), dlg.investigator(), dlg.description(), &error);
    if (id <= 0) {
        QMessageBox::critical(this, "Create Case Failed", error);
        return;
    }
    reloadCaseSelector(id);
    statusBar()->showMessage("Created case: " + dlg.caseTitle(), 4000);
}

void MainWindow::importFile()
{
    if (!caseOpen()) return;
    const QString path = QFileDialog::getOpenFileName(this, "Select Evidence File");
    if (path.isEmpty()) return;
    const QString source = QInputDialog::getText(this, "Acquisition Details", "Source / how obtained:");
    const QString error = importPath(path, source);
    if (!error.isEmpty() && !Evidence::cancelled)
        QMessageBox::critical(this, "Import Failed", error);
    refresh();
}

void MainWindow::verify()
{
    const QString copy = selected(1);
    if (copy.isEmpty()) {
        QMessageBox::information(this, "ForenSight", "Select an evidence row first.");
        return;
    }
    const QString now = hashInBackground(copy);
    if (Evidence::cancelled) return;
    const QString recorded = selected(5);
    const QString result = now.isEmpty() ? "UNREADABLE" : (now == recorded ? "MATCH" : "MISMATCH");
    saveResult("verify", result);
    log(caseId(), "verify", "Verified " + QFileInfo(selected(0)).fileName() + ": " + result, selectedEvidenceId());
    refresh();
    QMessageBox::information(this, "Working Copy Integrity",
                             QString("Result: %1\n\nRecorded SHA-256:\n%2\n\nComputed SHA-256:\n%3")
                                 .arg(result, recorded, now.isEmpty() ? "(unreadable)" : now));
}

void MainWindow::inspect()
{
    const QString copy = selected(1);
    if (copy.isEmpty()) {
        QMessageBox::information(this, "ForenSight", "Select an evidence row on Evidence Manager first.");
        return;
    }
    QFile file(copy);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Unreadable File", "Cannot open working copy: " + file.errorString());
        return;
    }
    const QString originalPath = selected(0);
    const Evidence::MetadataInfo info = Evidence::analyzeMetadata(copy, originalPath);
    const QString summaryText = Evidence::formatMetadataText(info);
    saveResult("metadata", summaryText);
    applyMetadataToPanels(copy, originalPath);

    QString raw = summaryText + "\n\nFirst 4 KB Hex Preview:\n";
    const QByteArray data = file.read(4096);
    for (int off = 0; off < data.size(); off += 16) {
        const QByteArray row = data.mid(off, 16);
        QString ascii;
        for (char c : row) ascii += (uchar(c) >= 32 && uchar(c) < 127) ? QChar(c) : QChar('.');
        raw += QString("%1  %2 %3\n")
                   .arg(off, 8, 16, QChar('0'))
                   .arg(QString::fromLatin1(row.toHex(' ')).toUpper(), -47)
                   .arg(ascii);
    }
    m_details->setPlainText(raw);
    log(caseId(), "metadata", "Analyzed metadata for " + info.fileName, selectedEvidenceId());
    refresh();
    navigateTo(4); // Metadata Analyzer
}

void MainWindow::exportReport()
{
    if (!caseId()) {
        QMessageBox::information(this, "ForenSight", "Select a case first.");
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, "Export CSV Report", "forensight_report.csv", "CSV (*.csv)");
    if (path.isEmpty()) return;
    QString error;
    if (!Report::csv(caseId(), path, &error)) {
        QMessageBox::critical(this, "Export Failed", error);
        return;
    }
    Database::recordReport(caseId(), "CSV", path);
    log(caseId(), "report", "Exported CSV report to " + QFileInfo(path).fileName());
    refresh();
    statusBar()->showMessage("CSV report exported: " + path, 5000);
}
