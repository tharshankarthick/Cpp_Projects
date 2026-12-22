#include "database/Database.h"
#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>

bool Database::run(const QString &sql, const QVariantList &values, QString *error)
{
    QSqlQuery q;
    bool ok = q.prepare(sql);
    for (const QVariant &v : values) q.addBindValue(v);
    ok = ok && q.exec();
    if (!ok && error) *error = q.lastError().text();
    return ok;
}

static bool ensureColumn(const QSqlDatabase &db, const QString &table, const QString &col, const QString &defSql, QString *error)
{
    if (db.record(table).contains(col)) return true;
    return Database::run(QString("ALTER TABLE %1 ADD COLUMN %2 %3").arg(table, col, defSql), {}, error);
}

bool Database::open(const QString &path, QString *error)
{
    QSqlDatabase db = QSqlDatabase::contains() ? QSqlDatabase::database() : QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(path);
    if (!db.open()) {
        if (error) *error = db.lastError().text();
        return false;
    }

    const bool ok = run("PRAGMA foreign_keys = ON", {}, error)
        && run("CREATE TABLE IF NOT EXISTS cases("
               "id INTEGER PRIMARY KEY AUTOINCREMENT,"
               "title TEXT NOT NULL,"
               "investigator TEXT NOT NULL,"
               "created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)", {}, error)
        && run("CREATE TABLE IF NOT EXISTS evidence("
               "id INTEGER PRIMARY KEY AUTOINCREMENT,"
               "case_id INTEGER NOT NULL REFERENCES cases(id),"
               "original TEXT NOT NULL,"
               "copy TEXT NOT NULL,"
               "size INTEGER NOT NULL,"
               "type TEXT,"
               "source TEXT,"
               "sha256 TEXT NOT NULL)", {}, error)
        && run("CREATE TABLE IF NOT EXISTS audit_logs("
               "id INTEGER PRIMARY KEY AUTOINCREMENT,"
               "case_id INTEGER NOT NULL REFERENCES cases(id),"
               "event TEXT NOT NULL,"
               "at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)", {}, error)
        && ensureColumn(db, "cases", "status", "TEXT NOT NULL DEFAULT 'open'", error)
        && ensureColumn(db, "cases", "case_code", "TEXT", error)
        && ensureColumn(db, "cases", "description", "TEXT DEFAULT ''", error)
        && ensureColumn(db, "cases", "updated_at", "TEXT", error)
        && ensureColumn(db, "evidence", "imported_at", "TEXT", error)
        && ensureColumn(db, "evidence", "original_modified_at", "TEXT", error)
        && ensureColumn(db, "audit_logs", "event_type", "TEXT NOT NULL DEFAULT 'system'", error)
        && ensureColumn(db, "audit_logs", "evidence_id", "INTEGER", error)
        && run("CREATE TABLE IF NOT EXISTS analysis_results("
               "id INTEGER PRIMARY KEY AUTOINCREMENT,"
               "evidence_id INTEGER NOT NULL REFERENCES evidence(id) ON DELETE CASCADE,"
               "kind TEXT NOT NULL,"
               "detail TEXT NOT NULL,"
               "at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)", {}, error)
        && run("CREATE TABLE IF NOT EXISTS reports("
               "id INTEGER PRIMARY KEY AUTOINCREMENT,"
               "case_id INTEGER NOT NULL REFERENCES cases(id) ON DELETE CASCADE,"
               "format TEXT NOT NULL,"
               "path TEXT NOT NULL,"
               "created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)", {}, error);

    if (!ok) return false;

    // Backfill case_code for any legacy v1/v2 cases missing one
    QSqlQuery q("SELECT id, created_at FROM cases WHERE case_code IS NULL OR case_code = ''");
    while (q.next()) {
        const int id = q.value(0).toInt();
        const QString year = q.value(1).toString().left(4);
        const QString yr = (year.size() == 4) ? year : QString::number(QDateTime::currentDateTimeUtc().date().year());
        const QString code = QString("FS-%1-%2").arg(yr).arg(id, 4, 10, QChar('0'));
        run("UPDATE cases SET case_code=? WHERE id=?", {code, id}, nullptr);
    }
    return true;
}

QString Database::nextCaseCode()
{
    QSqlQuery q("SELECT COALESCE(MAX(id), 0) + 1 FROM cases");
    const int next = q.next() ? q.value(0).toInt() : 1;
    const int year = QDateTime::currentDateTimeUtc().date().year();
    return QString("FS-%1-%2").arg(year).arg(next, 4, 10, QChar('0'));
}

bool Database::logEvent(int caseId, const QString &eventType, const QString &event, int evidenceId, QString *error)
{
    const QVariant evId = evidenceId > 0 ? QVariant(evidenceId) : QVariant();
    return run("INSERT INTO audit_logs(case_id, event_type, event, evidence_id) VALUES(?,?,?,?)",
               {caseId, eventType, event, evId}, error);
}

bool Database::recordReport(int caseId, const QString &format, const QString &path, QString *error)
{
    return run("INSERT INTO reports(case_id, format, path) VALUES(?,?,?)", {caseId, format, path}, error);
}

Database::DashboardStats Database::loadStats()
{
    DashboardStats s;
    QSqlQuery q("SELECT "
                "(SELECT COUNT(*) FROM cases),"
                "(SELECT COUNT(*) FROM cases WHERE status='open'),"
                "(SELECT COUNT(*) FROM evidence),"
                "(SELECT COUNT(*) FROM analysis_results WHERE kind='metadata'),"
                "(SELECT COUNT(*) FROM analysis_results WHERE kind='verify'),"
                "(SELECT COUNT(*) FROM reports)");
    if (q.next()) {
        s.totalCases = q.value(0).toInt();
        s.openCases = q.value(1).toInt();
        s.totalEvidence = q.value(2).toInt();
        s.totalAnalyses = q.value(3).toInt();
        s.totalChecks = q.value(4).toInt();
        s.totalReports = q.value(5).toInt();
    }

    QSqlQuery v("SELECT COALESCE((SELECT detail FROM analysis_results r WHERE r.evidence_id=e.id "
                "AND r.kind='verify' ORDER BY r.id DESC LIMIT 1), 'Not verified') AS st, COUNT(*) "
                "FROM evidence e GROUP BY st");
    while (v.next()) {
        const QString st = v.value(0).toString();
        const int n = v.value(1).toInt();
        if (st == "MATCH") s.matchCount = n;
        else if (st == "MISMATCH") s.mismatchCount = n;
        else if (st == "UNREADABLE") s.unreadableCount = n;
        else s.notVerifiedCount += n;
    }
    return s;
}

static Database::CaseRecord readCaseRow(const QSqlQuery &q)
{
    Database::CaseRecord c;
    c.id = q.value(0).toInt();
    c.caseCode = q.value(1).toString();
    c.title = q.value(2).toString();
    c.investigator = q.value(3).toString();
    c.description = q.value(4).toString();
    c.status = q.value(5).toString();
    c.createdAt = q.value(6).toString();
    c.updatedAt = q.value(7).toString();
    c.evidenceCount = q.value(8).toInt();
    return c;
}

QList<Database::CaseRecord> Database::listCases(const QString &search, const QString &statusFilter)
{
    QList<CaseRecord> out;
    QString sql = "SELECT id, COALESCE(case_code,''), title, investigator, COALESCE(description,''), "
                  "status, created_at, COALESCE(updated_at, created_at), "
                  "(SELECT COUNT(*) FROM evidence e WHERE e.case_id=cases.id) FROM cases WHERE 1=1";
    QVariantList args;
    if (!statusFilter.isEmpty() && statusFilter != "all") {
        sql += " AND status=?";
        args << statusFilter;
    }
    if (!search.trimmed().isEmpty()) {
        sql += " AND (title LIKE ? OR investigator LIKE ? OR case_code LIKE ? OR COALESCE(description,'') LIKE ?)";
        const QString pat = "%" + search.trimmed() + "%";
        args << pat << pat << pat << pat;
    }
    sql += " ORDER BY id DESC";

    QSqlQuery q;
    q.prepare(sql);
    for (const QVariant &v : args) q.addBindValue(v);
    if (q.exec()) {
        while (q.next()) out << readCaseRow(q);
    }
    return out;
}

Database::CaseRecord Database::getCase(int id)
{
    QSqlQuery q;
    q.prepare("SELECT id, COALESCE(case_code,''), title, investigator, COALESCE(description,''), "
              "status, created_at, COALESCE(updated_at, created_at), "
              "(SELECT COUNT(*) FROM evidence e WHERE e.case_id=cases.id) FROM cases WHERE id=?");
    q.addBindValue(id);
    if (q.exec() && q.next()) return readCaseRow(q);
    return {};
}

int Database::createCase(const QString &title, const QString &investigator, const QString &description, QString *error)
{
    if (title.trimmed().isEmpty() || investigator.trimmed().isEmpty()) {
        if (error) *error = "Case title and investigator name are required.";
        return 0;
    }
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        if (error) *error = db.lastError().text();
        return 0;
    }
    const QString now = QDateTime::currentDateTimeUtc().toString("yyyy-MM-dd HH:mm:ss");
    if (!run("INSERT INTO cases(case_code, title, investigator, description, status, updated_at) "
             "VALUES('', ?, ?, ?, 'open', ?)",
             {title.trimmed(), investigator.trimmed(), description.trimmed(), now}, error)) {
        db.rollback();
        return 0;
    }
    QSqlQuery q("SELECT last_insert_rowid()");
    if (!q.next()) {
        db.rollback();
        if (error) *error = "Failed to retrieve new case ID.";
        return 0;
    }
    const int id = q.value(0).toInt();
    const QString code = QString("FS-%1-%2").arg(QDateTime::currentDateTimeUtc().date().year()).arg(id, 4, 10, QChar('0'));
    if (!run("UPDATE cases SET case_code=? WHERE id=?", {code, id}, error)
        || !logEvent(id, "case", "Case created: " + title.trimmed(), 0, error)
        || !db.commit()) {
        db.rollback();
        return 0;
    }
    return id;
}

bool Database::updateCase(int id, const QString &title, const QString &investigator,
                          const QString &description, const QString &status, QString *error)
{
    if (id <= 0 || title.trimmed().isEmpty() || investigator.trimmed().isEmpty()) {
        if (error) *error = "Valid case ID, title, and investigator are required.";
        return false;
    }
    const QString now = QDateTime::currentDateTimeUtc().toString("yyyy-MM-dd HH:mm:ss");
    return run("UPDATE cases SET title=?, investigator=?, description=?, status=?, updated_at=? WHERE id=?",
               {title.trimmed(), investigator.trimmed(), description.trimmed(), status, now, id}, error);
}

bool Database::deleteCaseWithCopies(int id, QStringList *copiesToDelete, QString *error)
{
    if (id <= 0) return false;
    QStringList copies;
    QSqlQuery q;
    q.prepare("SELECT copy FROM evidence WHERE case_id=?");
    q.addBindValue(id);
    if (!q.exec()) {
        if (error) *error = q.lastError().text();
        return false;
    }
    while (q.next()) copies << q.value(0).toString();
    q.finish();

    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        if (error) *error = db.lastError().text();
        return false;
    }
    const bool ok = run("DELETE FROM reports WHERE case_id=?", {id}, error)
                 && run("DELETE FROM audit_logs WHERE case_id=?", {id}, error)
                 && run("DELETE FROM evidence WHERE case_id=?", {id}, error)
                 && run("DELETE FROM cases WHERE id=?", {id}, error);
    if (!ok || !db.commit()) {
        db.rollback();
        return false;
    }
    if (copiesToDelete) *copiesToDelete = copies;
    return true;
}
