// Extra UI state sync: dashboard visuals, case card, evidence panel, metadata tables, report history.
#include "ui/MainWindow.h"
#include "ui/Theme.h"
#include "core/Evidence.h"
#include "database/Database.h"
#include <QtWidgets>
#include <QSqlQuery>
#include <QSqlQueryModel>

static void setBadge(QLabel *lbl, const QString &text, const QString &styleName)
{
    if (!lbl) return;
    lbl->setText(text);
    lbl->setObjectName(styleName);
    lbl->style()->unpolish(lbl);
    lbl->style()->polish(lbl);
}

static void fillKV(QTableWidget *t, const QList<QPair<QString, QString>> &rows)
{
    if (!t) return;
    t->setRowCount(rows.size());
    for (int i = 0; i < rows.size(); ++i) {
        auto *k = new QTableWidgetItem(rows[i].first);
        k->setForeground(QColor(Theme::TextMuted));
        auto *v = new QTableWidgetItem(rows[i].second);
        t->setItem(i, 0, k);
        t->setItem(i, 1, v);
    }
}

void MainWindow::saveResult(const QString &kind, const QString &detail)
{
    QString error;
    if (!Database::run("INSERT INTO analysis_results(evidence_id, kind, detail) "
                       "SELECT id, ?, ? FROM evidence WHERE copy=?",
                       {kind, detail, selected(1)}, &error))
        QMessageBox::warning(this, "Could Not Save Result", error);
}

void MainWindow::refreshExtras()
{
    m_activityModel->setQuery(
        "SELECT at AS 'When (UTC)', COALESCE(event_type,'system') AS 'Type', event AS 'Activity' "
        "FROM audit_logs ORDER BY id DESC LIMIT 12");
    if (m_recentActivityView) m_recentActivityView->resizeColumnsToContents();

    m_historyModel->setQuery(
        "SELECT r.at AS 'When (UTC)', e.original AS 'File', r.detail AS 'Result', e.sha256 AS 'SHA-256' "
        "FROM analysis_results r JOIN evidence e ON e.id=r.evidence_id "
        "WHERE r.kind='verify' ORDER BY r.id DESC");

    m_reportHistoryModel->setQuery(
        "SELECT r.created_at AS 'Generated (UTC)', COALESCE(c.case_code,'') AS 'Case', "
        "r.format AS 'Format', r.path AS 'Output Path' "
        "FROM reports r JOIN cases c ON c.id=r.case_id ORDER BY r.id DESC");

    const Database::DashboardStats st = Database::loadStats();
    const int counts[4] = {st.matchCount, st.mismatchCount, st.unreadableCount, st.notVerifiedCount};
    const char *labels[4] = {"MATCH", "MISMATCH", "UNREADABLE", "Not verified"};
    const int denom = qMax(st.totalEvidence, 1);
    for (int i = 0; i < 4; ++i) {
        if (m_bars[i]) {
            m_bars[i]->setRange(0, denom);
            m_bars[i]->setValue(counts[i]);
            m_bars[i]->setFormat(QString("%1: %2").arg(labels[i]).arg(counts[i]));
        }
    }
    if (m_donut)
        m_donut->setCounts(st.matchCount, st.mismatchCount, st.unreadableCount, st.notVerifiedCount);

    const Database::CaseRecord c = Database::getCase(caseId());
    if (c.id > 0) {
        setBadge(m_caseStatusBadge, c.status.toUpper(), c.status == "open" ? "badgeSuccess" : "badgeWarn");
        m_caseInfo->setText(
            QString("<b>%1</b> &nbsp;•&nbsp; %2<br>"
                    "Investigator: %3 &nbsp;|&nbsp; Created (UTC): %4 &nbsp;|&nbsp; Evidence Items: %5<br>"
                    "Description: %6")
                .arg(c.caseCode.toHtmlEscaped(),
                     c.title.toHtmlEscaped(),
                     c.investigator.toHtmlEscaped(),
                     c.createdAt.toHtmlEscaped())
                .arg(c.evidenceCount)
                .arg(c.description.isEmpty() ? "—" : c.description.toHtmlEscaped()));
        if (m_reportCaseSummary)
            m_reportCaseSummary->setText(
                QString("Active Case: <b>%1 — %2</b> (%3) &nbsp;|&nbsp; Investigator: %4 &nbsp;|&nbsp; %5 evidence item(s)")
                    .arg(c.caseCode.toHtmlEscaped(), c.title.toHtmlEscaped(), c.status.toUpper(),
                         c.investigator.toHtmlEscaped())
                    .arg(c.evidenceCount));
    } else {
        setBadge(m_caseStatusBadge, "NONE", "badgeInfo");
        m_caseInfo->setText("No case selected. Click '+ New Case' to create your first investigation.");
        if (m_reportCaseSummary)
            m_reportCaseSummary->setText("Select or create an investigation case to export reports.");
    }
}

void MainWindow::updateEvidenceDetailPanel()
{
    const QString copy = selected(1);
    if (copy.isEmpty()) {
        if (m_evDetailName) m_evDetailName->setText("Select an evidence item to view details");
        setBadge(m_evDetailBadge, "NO SELECTION", "badgeInfo");
        if (m_evDetailInfo) m_evDetailInfo->setText("Original files are never modified. ForenSight operates on read-only working copies.");
        return;
    }

    const QString orig = selected(0);
    const QString status = selected(6);
    const QString hash = selected(5);
    const qint64 sz = selected(2).toLongLong();
    const bool origExists = QFileInfo::exists(orig);

    m_evDetailName->setText(QFileInfo(orig).fileName());
    const QString badgeStyle = (status == "MATCH") ? "badgeSuccess"
                             : (status == "MISMATCH") ? "badgeDanger"
                             : (status == "UNREADABLE") ? "badgeWarn" : "badgeInfo";
    setBadge(m_evDetailBadge, status, badgeStyle);

    m_evDetailInfo->setText(
        QString("Source Path: %1 (%2)  |  Size: %3  |  Type: %4\nSHA-256: %5")
            .arg(orig, origExists ? "Accessible" : "Original missing — using working copy",
                 Evidence::formatSize(sz), selected(3), hash));
}

void MainWindow::applyMetadataToPanels(const QString &workingCopy, const QString &originalPath)
{
    const Evidence::MetadataInfo info = Evidence::analyzeMetadata(workingCopy, originalPath);
    m_metaFileTitle->setText(info.fileName + "  (" + info.sizeFormatted + ")");
    if (info.extensionMismatch)
        setBadge(m_metaStatusBadge, "MISMATCH", "badgeDanger");
    else if (!info.anomalies.isEmpty())
        setBadge(m_metaStatusBadge, "REVIEW", "badgeWarn");
    else
        setBadge(m_metaStatusBadge, "CONSISTENT", "badgeSuccess");

    fillKV(m_metaGeneral, {
        {"File Name", info.fileName},
        {"Extension", info.extension.isEmpty() ? "(none)" : "." + info.extension},
        {"File Size", QString("%1 (%2 bytes)").arg(info.sizeFormatted).arg(info.sizeBytes)},
        {"Magic Signature", info.magicLabel},
        {"Header Bytes (Hex)", info.magicHex.isEmpty() ? "—" : info.magicHex},
        {"MIME (Content)", info.mimeFromContent},
        {"MIME (Extension)", info.mimeFromExtension},
        {"Extension vs Signature", info.extensionMismatch ? "MISMATCH — review manually" : "Consistent"},
        {"Original Path Accessible", info.originalExists ? "Yes" : "No (read from working copy)"},
    });

    fillKV(m_metaTimestamps, {
        {"Filesystem Created", info.fsCreated + "  [OS metadata]"},
        {"Filesystem Modified", info.fsModified + "  [OS metadata]"},
        {"Filesystem Last Read", info.fsLastRead + "  [OS metadata]"},
        {"Embedded EXIF Date/Time", info.embeddedDateTime.isEmpty() ? "None found" : info.embeddedDateTime + "  [Embedded]"},
    });

    QList<QPair<QString, QString>> exifRows;
    for (const QString &e : info.exifEntries) {
        const int colon = e.indexOf(':');
        if (colon > 0) exifRows.append(qMakePair(e.left(colon), e.mid(colon + 1).trimmed()));
        else exifRows.append(qMakePair(QStringLiteral("EXIF"), e));
    }
    if (exifRows.isEmpty())
        exifRows.append(qMakePair(QStringLiteral("EXIF Status"),
                                  QStringLiteral("No EXIF metadata found in this file (supported for JPEG / TIFF).")));
    fillKV(m_metaExif, exifRows);

    m_metaAnomalies->setPlainText(
        info.anomalies.isEmpty()
            ? "No anomalies detected. Note: absence of anomalies does not prove file authenticity."
            : info.anomalies.join('\n'));
}
