#include "reports/Report.h"
#include "core/Evidence.h"
#include <QDateTime>
#include <QFileInfo>
#include <QPageLayout>
#include <QPdfWriter>
#include <QSaveFile>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QTextDocument>

static QString esc(const QString &s) { return s.toHtmlEscaped(); }

bool Report::manifest(int caseId, const QString &path, QString *error)
{
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly)) {
        if (error) *error = out.errorString();
        return false;
    }
    QSqlQuery q;
    q.prepare("SELECT sha256, original FROM evidence WHERE case_id=? ORDER BY id");
    q.addBindValue(caseId);
    if (!q.exec()) {
        if (error) *error = q.lastError().text();
        return false;
    }
    while (q.next())
        out.write((q.value(0).toString() + "  " + q.value(1).toString() + "\n").toUtf8());
    if (!out.commit()) {
        if (error) *error = out.errorString();
        return false;
    }
    return true;
}

bool Report::csv(int caseId, const QString &path, QString *error)
{
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly)) {
        if (error) *error = out.errorString();
        return false;
    }
    auto writeRow = [&](const QString &section, const QStringList &cells) {
        QString line = Evidence::csv(section);
        for (const QString &c : cells) line += "," + Evidence::csv(c);
        out.write((line + "\n").toUtf8());
    };

    writeRow("SECTION", {"FIELD_1", "FIELD_2", "FIELD_3", "FIELD_4", "FIELD_5", "FIELD_6"});

    struct Sec { const char *name; const char *sql; };
    static const Sec kSecs[] = {
        {"CASE",     "SELECT id, COALESCE(case_code,''), title, investigator, status, created_at, COALESCE(description,'') FROM cases WHERE id=?"},
        {"EVIDENCE", "SELECT original, size, COALESCE(type,''), COALESCE(source,''), sha256, COALESCE((SELECT detail FROM analysis_results r WHERE r.evidence_id=evidence.id AND r.kind='verify' ORDER BY r.id DESC LIMIT 1),'Not verified') FROM evidence WHERE case_id=? ORDER BY id"},
        {"ANALYSIS", "SELECT e.original, r.kind, r.detail, r.at FROM analysis_results r JOIN evidence e ON e.id=r.evidence_id WHERE e.case_id=? ORDER BY r.id"},
        {"EVENT",    "SELECT at, COALESCE(event_type,'system'), event FROM audit_logs WHERE case_id=? ORDER BY id"},
    };
    for (const Sec &s : kSecs) {
        QSqlQuery q;
        q.prepare(s.sql);
        q.addBindValue(caseId);
        if (!q.exec()) {
            if (error) *error = q.lastError().text();
            return false;
        }
        while (q.next()) {
            QStringList cells;
            for (int i = 0; i < q.record().count(); ++i) cells << q.value(i).toString();
            writeRow(QString::fromLatin1(s.name), cells);
        }
    }
    if (!out.commit()) {
        if (error) *error = out.errorString();
        return false;
    }
    return true;
}

bool Report::pdf(int caseId, const QString &path, QString *error)
{
    QSqlQuery cq;
    cq.prepare("SELECT id, COALESCE(case_code,''), title, investigator, COALESCE(description,''), status, created_at "
               "FROM cases WHERE id=?");
    cq.addBindValue(caseId);
    if (!cq.exec() || !cq.next()) {
        if (error) *error = cq.lastError().text().isEmpty() ? "Case not found." : cq.lastError().text();
        return false;
    }

    const QString caseCode = cq.value(1).toString();
    const QString title = cq.value(2).toString();
    const QString investigator = cq.value(3).toString();
    const QString description = cq.value(4).toString();
    const QString status = cq.value(5).toString().toUpper();
    const QString createdAt = cq.value(6).toString();
    const QString generatedAt = QDateTime::currentDateTimeUtc().toString("yyyy-MM-dd HH:mm:ss 'UTC'");

    QString html;
    html += "<html><head><style>"
            "body{font-family:'Segoe UI',Arial,sans-serif;font-size:10pt;color:#1E293B;}"
            "h1{color:#0F172A;font-size:19pt;margin:0;}"
            "h2{color:#0284C7;font-size:13pt;border-bottom:2px solid #0EA5E9;padding-bottom:4px;margin-top:18px;}"
            "table{width:100%;border-collapse:collapse;margin-top:8px;font-size:9pt;}"
            "th{background:#0F172A;color:#F8FAFC;text-align:left;padding:6px;}"
            "td{border:1px solid #CBD5E1;padding:6px;vertical-align:top;}"
            ".meta td{background:#F8FAFC;}"
            ".mono{font-family:Consolas,'Courier New',monospace;font-size:8pt;}"
            ".banner{background:#0B1120;color:#F8FAFC;padding:14px;border-left:6px solid #0EA5E9;}"
            ".sub{color:#94A3B8;font-size:9pt;}"
            ".note{background:#F1F5F9;border-left:4px solid #F59E0B;padding:8px;margin-top:16px;font-size:8.5pt;color:#334155;}"
            "</style></head><body>";

    html += QString("<div class='banner'>"
                    "<h1 style='color:#F8FAFC;'>FORENSIGHT — Investigation Report</h1>"
                    "<p class='sub'>Every Byte Tells a Story &nbsp;|&nbsp; Generated: %1</p>"
                    "</div>").arg(esc(generatedAt));

    html += "<h2>1. Case Summary</h2><table class='meta'>"
            "<tr><td><b>Case ID</b></td><td>" + esc(caseCode) + " (#" + QString::number(caseId) + ")</td>"
            "<td><b>Status</b></td><td>" + esc(status) + "</td></tr>"
            "<tr><td><b>Title</b></td><td>" + esc(title) + "</td>"
            "<td><b>Investigator</b></td><td>" + esc(investigator) + "</td></tr>"
            "<tr><td><b>Created (UTC)</b></td><td colspan='3'>" + esc(createdAt) + "</td></tr>"
            "<tr><td><b>Description</b></td><td colspan='3'>" + esc(description.isEmpty() ? "—" : description).replace("\n", "<br>") + "</td></tr>"
            "</table>";

    // Evidence Table
    html += "<h2>2. Evidence Inventory &amp; Integrity</h2>"
            "<table><tr><th>File Name</th><th>Size</th><th>Type</th><th>Source</th><th>Integrity</th><th>SHA-256 (Working Copy)</th></tr>";
    QSqlQuery eq;
    eq.prepare("SELECT original, size, COALESCE(type,''), COALESCE(source,''), sha256, "
               "COALESCE((SELECT detail FROM analysis_results r WHERE r.evidence_id=evidence.id "
               "AND r.kind='verify' ORDER BY r.id DESC LIMIT 1),'Not verified') "
               "FROM evidence WHERE case_id=? ORDER BY id");
    eq.addBindValue(caseId);
    if (!eq.exec()) { if (error) *error = eq.lastError().text(); return false; }
    int evCount = 0;
    while (eq.next()) {
        ++evCount;
        const QString fileName = QFileInfo(eq.value(0).toString()).fileName();
        html += QString("<tr><td>%1</td><td>%2</td><td>%3</td><td>%4</td><td><b>%5</b></td><td class='mono'>%6</td></tr>")
                    .arg(esc(fileName), esc(Evidence::formatSize(eq.value(1).toLongLong())),
                         esc(eq.value(2).toString()), esc(eq.value(3).toString()),
                         esc(eq.value(5).toString()), esc(eq.value(4).toString()));
    }
    if (evCount == 0) html += "<tr><td colspan='6'><i>No evidence recorded for this case.</i></td></tr>";
    html += "</table>";

    // Analysis Findings
    html += "<h2>3. Analysis Results</h2>";
    QSqlQuery aq;
    aq.prepare("SELECT e.original, r.kind, r.detail, r.at FROM analysis_results r "
               "JOIN evidence e ON e.id=r.evidence_id WHERE e.case_id=? ORDER BY r.id");
    aq.addBindValue(caseId);
    if (!aq.exec()) { if (error) *error = aq.lastError().text(); return false; }
    int aCount = 0;
    html += "<table><tr><th>Recorded (UTC)</th><th>File</th><th>Type</th><th>Detail</th></tr>";
    while (aq.next()) {
        ++aCount;
        html += QString("<tr><td>%1</td><td>%2</td><td>%3</td><td>%4</td></tr>")
                    .arg(esc(aq.value(3).toString()),
                         esc(QFileInfo(aq.value(0).toString()).fileName()),
                         esc(aq.value(1).toString().toUpper()),
                         esc(aq.value(2).toString()).replace("\n", "<br>"));
    }
    if (aCount == 0) html += "<tr><td colspan='4'><i>No analysis records recorded yet.</i></td></tr>";
    html += "</table>";

    // Timeline
    html += "<h2>4. Application-Recorded Investigation Timeline</h2>"
            "<table><tr><th>Recorded (UTC)</th><th>Category</th><th>Event</th></tr>";
    QSqlQuery tq;
    tq.prepare("SELECT at, COALESCE(event_type,'system'), event FROM audit_logs WHERE case_id=? ORDER BY id");
    tq.addBindValue(caseId);
    if (!tq.exec()) { if (error) *error = tq.lastError().text(); return false; }
    while (tq.next()) {
        html += QString("<tr><td>%1</td><td>%2</td><td>%3</td></tr>")
                    .arg(esc(tq.value(0).toString()), esc(tq.value(1).toString().toUpper()), esc(tq.value(2).toString()));
    }
    html += "</table>";

    html += "<div class='note'><b>Forensic Notice:</b> ForenSight is an educational digital forensics toolkit. "
            "Application-recorded timeline entries reflect when actions occurred inside ForenSight and are distinct "
            "from extracted filesystem or embedded EXIF timestamps. A matching SHA-256 hash verifies byte-level "
            "consistency between working copy and recorded hash, but does not by itself establish authenticity or "
            "legal chain of custody.</div></body></html>";

    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly)) {
        if (error) *error = out.errorString();
        return false;
    }
    {
        QPdfWriter writer(&out);
        writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setPageMargins(QMarginsF(14, 14, 14, 14), QPageLayout::Millimeter);
        QTextDocument doc;
        doc.setHtml(html);
        doc.print(&writer);
    }
    if (!out.commit()) {
        if (error) *error = out.errorString();
        return false;
    }
    return true;
}
