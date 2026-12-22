// Background tasks, folder import, case editing/deletion, hex viewer, hash tools, PDF & manifest export.
#include "ui/MainWindow.h"
#include "ui/CaseDialog.h"
#include "core/Evidence.h"
#include "database/Database.h"
#include "reports/Report.h"
#include <QtWidgets>
#include <QtConcurrent>
#include <QMimeDatabase>
#include <QSqlQuery>

template <class F>
static auto runBackground(QWidget *parent, const QString &label, F work)
{
    Evidence::cancelled = false;
    QProgressDialog busy(label, "Cancel", 0, 0, parent);
    busy.setWindowTitle("ForenSight");
    busy.setWindowModality(Qt::ApplicationModal);
    busy.setMinimumDuration(120);
    QFutureWatcher<decltype(work())> watcher;
    QEventLoop loop;
    QObject::connect(&watcher, &QFutureWatcherBase::finished, &loop, &QEventLoop::quit);
    watcher.setFuture(QtConcurrent::run(work));
    QObject::connect(&busy, &QProgressDialog::canceled, [] { Evidence::cancelled = true; });
    loop.exec();
    return watcher.result();
}

QString MainWindow::hashInBackground(const QString &path)
{
    return runBackground(this, "Calculating SHA-256 hash...", [path] { return Evidence::sha256(path); });
}

bool MainWindow::caseOpen()
{
    const Database::CaseRecord c = Database::getCase(caseId());
    if (c.id > 0 && c.status == "open") return true;
    QMessageBox::information(this, "ForenSight", "Create or reopen an investigation case first.");
    return false;
}

QString MainWindow::importPath(const QString &path, const QString &source)
{
    struct Result { QString copy, hash, error; };
    const QString workspace = m_workspace;
    const Result r = runBackground(this, "Creating verified working copy...", [path, workspace] {
        Result out;
        out.copy = Evidence::makeCopy(path, workspace, &out.hash, &out.error);
        return out;
    });
    if (r.copy.isEmpty()) return r.error;

    const QFileInfo fi(path);
    const QString type = QMimeDatabase().mimeTypeForFile(r.copy, QMimeDatabase::MatchContent).name();
    const QString modTime = fi.lastModified().isValid()
                                ? fi.lastModified().toUTC().toString("yyyy-MM-dd HH:mm:ss 'UTC'")
                                : QString();
    const QString now = QDateTime::currentDateTimeUtc().toString("yyyy-MM-dd HH:mm:ss 'UTC'");

    QString error;
    if (!Database::run("INSERT INTO evidence(case_id, original, copy, size, type, source, sha256, imported_at, original_modified_at) "
                       "VALUES(?,?,?,?,?,?,?,?,?)",
                       {caseId(), path, r.copy, fi.size(), type, source, r.hash, now, modTime}, &error)) {
        QFile::setPermissions(r.copy, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
        QFile::remove(r.copy);
        return error;
    }
    QSqlQuery idq("SELECT last_insert_rowid()");
    const int evId = idq.next() ? idq.value(0).toInt() : 0;
    log(caseId(), "evidence", "Imported " + fi.fileName() + " (" + Evidence::formatSize(fi.size()) + ")", evId);
    return {};
}

void MainWindow::importFolder()
{
    if (!caseOpen()) return;
    const QString dir = QFileDialog::getExistingDirectory(this, "Select Evidence Folder");
    if (dir.isEmpty()) return;
    const QString source = QInputDialog::getText(this, "Acquisition Details", "Source / how obtained:");
    Evidence::cancelled = false;
    QDirIterator it(dir, QDir::Files | QDir::Hidden | QDir::NoSymLinks, QDirIterator::Subdirectories);
    int done = 0;
    QStringList failed;
    while (it.hasNext()) {
        if (Evidence::cancelled) break;
        const QString path = it.next();
        const QString error = importPath(path, source);
        if (error.isEmpty()) ++done;
        else failed << path + ": " + error;
    }
    refresh();
    QMessageBox box(QMessageBox::Information, "Folder Import Complete",
                    QString("Imported: %1   Failed: %2").arg(done).arg(failed.size()), QMessageBox::Ok, this);
    if (!failed.isEmpty()) box.setDetailedText(failed.join('\n'));
    box.exec();
}

void MainWindow::editCase()
{
    const Database::CaseRecord c = Database::getCase(caseId());
    if (c.id <= 0) {
        QMessageBox::information(this, "ForenSight", "Select a case to edit.");
        return;
    }
    CaseDialog dlg(this, "Edit Investigation Case", true);
    dlg.setValues(c.title, c.investigator, c.description, c.status, c.caseCode);
    if (dlg.exec() != QDialog::Accepted) return;

    QString error;
    if (!Database::updateCase(c.id, dlg.caseTitle(), dlg.investigator(), dlg.description(), dlg.status(), &error)) {
        QMessageBox::critical(this, "Update Failed", error);
        return;
    }
    log(c.id, "case", "Updated case details (" + dlg.status() + ")");
    reloadCaseSelector(c.id);
}

void MainWindow::toggleCase()
{
    const Database::CaseRecord c = Database::getCase(caseId());
    if (c.id <= 0) return;
    const QString next = (c.status == "open") ? "closed" : "open";
    QString error;
    if (!Database::updateCase(c.id, c.title, c.investigator, c.description, next, &error)) {
        QMessageBox::critical(this, "Error", error);
        return;
    }
    log(c.id, "case", "Case marked " + next);
    refresh();
}

void MainWindow::deleteCase()
{
    const int id = caseId();
    if (id <= 0) return;
    if (QInputDialog::getText(this, "Delete Case",
            "This permanently removes case records, audit logs, and working copies (originals remain untouched).\n"
            "Type DELETE to confirm:") != "DELETE")
        return;

    QStringList copies;
    QString error;
    if (!Database::deleteCaseWithCopies(id, &copies, &error)) {
        QMessageBox::critical(this, "Delete Failed", error);
        return;
    }
    for (const QString &c : copies) {
        QFile::setPermissions(c, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
        QFile::remove(c);
    }
    reloadCaseSelector();
    statusBar()->showMessage("Case deleted. Original evidence files were not modified.", 5000);
}

QString MainWindow::activeHexPath() const
{
    return !m_externalHexPath.isEmpty() ? m_externalHexPath : selected(1);
}

void MainWindow::openHexFile()
{
    const QString path = QFileDialog::getOpenFileName(this, "Open File in Read-Only Hex Viewer");
    if (path.isEmpty()) return;
    m_externalHexPath = path;
    showHex(0);
}

void MainWindow::showHex(qint64 offset)
{
    const QString path = activeHexPath();
    if (path.isEmpty()) {
        m_hex->setPlainText("Select an evidence item on Evidence Manager or click 'Open File (Read-Only)'.");
        m_hexFileInfo->setText("No file loaded.");
        m_hexOffsetLabel->setText("Offset: 0x00000000");
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        m_hex->setPlainText("Cannot open file in read-only mode: " + file.errorString());
        m_hexFileInfo->setText("Unreadable: " + path);
        return;
    }
    const qint64 fsize = file.size();
    m_offset = fsize > 0 ? (qBound<qint64>(0, offset, fsize - 1) / 16 * 16) : 0;
    file.seek(m_offset);
    const QByteArray data = file.read(4096);

    QString text;
    text.reserve(data.size() * 5);
    text += "OFFSET      00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F   ASCII\n";
    text += "----------  -------------------------------------------------  ----------------\n";
    for (int i = 0; i < data.size(); i += 16) {
        const QByteArray row = data.mid(i, 16);
        QString hexPart;
        QString ascii;
        for (int b = 0; b < 16; ++b) {
            if (b == 8) hexPart += ' ';
            if (b < row.size()) {
                hexPart += QString("%1 ").arg(uchar(row[b]), 2, 16, QChar('0')).toUpper();
                const uchar ch = uchar(row[b]);
                ascii += (ch >= 32 && ch < 127) ? QChar(ch) : QChar('.');
            } else {
                hexPart += "   ";
            }
        }
        text += QString("%1    %2 %3\n")
                    .arg(m_offset + i, 8, 16, QChar('0')).toUpper()
                    .arg(hexPart)
                    .arg(ascii);
    }
    if (data.isEmpty()) text += "(empty file - 0 bytes)\n";

    m_hex->setPlainText(text);
    const QString displayName = m_externalHexPath.isEmpty() ? QFileInfo(selected(0)).fileName() : QFileInfo(path).fileName();
    m_hexFileInfo->setText(QString("READ-ONLY: %1  •  Size: %2 (%3 bytes)")
                               .arg(displayName, Evidence::formatSize(fsize)).arg(fsize));
    m_hexOffsetLabel->setText(QString("Offset: 0x%1").arg(m_offset, 8, 16, QChar('0')).toUpper());
}

void MainWindow::searchHex(const QString &term, bool isHex)
{
    const QString path = activeHexPath();
    if (path.isEmpty() || term.isEmpty()) return;
    const QByteArray needle = isHex ? QByteArray::fromHex(term.toLatin1()) : term.toUtf8();
    if (needle.isEmpty()) {
        QMessageBox::information(this, "Search", "Enter valid search text or hexadecimal bytes.");
        return;
    }
    const qint64 from = m_offset;
    qint64 at = runBackground(this, "Searching file...", [path, needle, from] {
        return Evidence::find(path, needle, from + 1);
    });
    if (at < 0) {
        at = runBackground(this, "Wrapping search from start...", [path, needle] {
            return Evidence::find(path, needle, 0);
        });
    }
    if (at < 0) {
        QMessageBox::information(this, "Hex Search", "Pattern not found.");
        return;
    }
    showHex(at);
    statusBar()->showMessage(QString("Match found at offset 0x%1").arg(at, 8, 16, QChar('0')).toUpper(), 5000);
}

void MainWindow::hashStandaloneFile()
{
    const QString path = m_hashPathEdit->text().trimmed();
    if (path.isEmpty() || !QFileInfo::exists(path)) {
        QMessageBox::information(this, "Hash File", "Please select an existing file.");
        return;
    }
    const QString digest = hashInBackground(path);
    if (digest.isEmpty()) {
        m_hashOutput->clear();
        m_hashResultLabel->setText("Could not read file or operation cancelled.");
        return;
    }
    m_hashOutput->setText(digest);
    m_hashResultLabel->setText("SHA-256 computed for " + QFileInfo(path).fileName() + " (" + Evidence::formatSize(QFileInfo(path).size()) + ")");
}

void MainWindow::compareFiles()
{
    const QString a = m_compareA->text().trimmed().isEmpty()
                          ? QFileDialog::getOpenFileName(this, "First File")
                          : m_compareA->text().trimmed();
    if (a.isEmpty()) return;
    const QString b = m_compareB->text().trimmed().isEmpty()
                          ? QFileDialog::getOpenFileName(this, "Second File")
                          : m_compareB->text().trimmed();
    if (b.isEmpty()) return;
    m_compareA->setText(a);
    m_compareB->setText(b);

    const QString ha = hashInBackground(a);
    const QString hb = hashInBackground(b);
    if (ha.isEmpty() || hb.isEmpty()) {
        m_compareResult->setText("Unreadable");
        m_compareResult->setObjectName("badgeWarn");
    } else if (ha == hb) {
        m_compareResult->setText("IDENTICAL");
        m_compareResult->setObjectName("badgeSuccess");
    } else {
        m_compareResult->setText("DIFFERENT");
        m_compareResult->setObjectName("badgeDanger");
    }
    m_compareResult->style()->unpolish(m_compareResult);
    m_compareResult->style()->polish(m_compareResult);

    QMessageBox::information(this, "File Comparison",
                             ha.isEmpty() || hb.isEmpty()
                                 ? QString("One or both files could not be read.")
                                 : QString("%1\n\nFile A: %2\n%3\n\nFile B: %4\n%5")
                                       .arg(ha == hb ? "Contents are IDENTICAL (matching SHA-256)."
                                                     : "Contents are DIFFERENT (SHA-256 mismatch).",
                                            QFileInfo(a).fileName(), ha,
                                            QFileInfo(b).fileName(), hb));
}

void MainWindow::exportManifest()
{
    if (!caseId()) {
        QMessageBox::information(this, "ForenSight", "Select a case first.");
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, "Export SHA-256 Manifest", "manifest.sha256", "SHA-256 Manifest (*.sha256);;Text (*.txt)");
    if (path.isEmpty()) return;
    QString error;
    if (!Report::manifest(caseId(), path, &error)) {
        QMessageBox::critical(this, "Export Failed", error);
        return;
    }
    log(caseId(), "report", "Exported SHA-256 manifest to " + QFileInfo(path).fileName());
    refresh();
    statusBar()->showMessage("Manifest exported: " + path, 5000);
}

void MainWindow::exportPdf()
{
    if (!caseId()) {
        QMessageBox::information(this, "ForenSight", "Select a case first.");
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, "Export PDF Report", "forensight_report.pdf", "PDF (*.pdf)");
    if (path.isEmpty()) return;
    QString error;
    if (!Report::pdf(caseId(), path, &error)) {
        QMessageBox::critical(this, "Export Failed", error);
        return;
    }
    Database::recordReport(caseId(), "PDF", path);
    log(caseId(), "report", "Exported PDF report to " + QFileInfo(path).fileName());
    refresh();
    statusBar()->showMessage("PDF report exported: " + path, 5000);
}
