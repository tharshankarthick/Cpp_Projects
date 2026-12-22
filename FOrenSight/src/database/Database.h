#pragma once
#include <QList>
#include <QString>
#include <QVariantList>

namespace Database {

struct CaseRecord {
    int id = 0;
    QString caseCode;
    QString title;
    QString investigator;
    QString description;
    QString status;
    QString createdAt;
    QString updatedAt;
    int evidenceCount = 0;
};

struct DashboardStats {
    int totalCases = 0;
    int openCases = 0;
    int totalEvidence = 0;
    int totalAnalyses = 0;
    int totalChecks = 0;
    int matchCount = 0;
    int mismatchCount = 0;
    int unreadableCount = 0;
    int notVerifiedCount = 0;
    int totalReports = 0;
};

bool open(const QString &path, QString *error);
bool run(const QString &sql, const QVariantList &values, QString *error);

QString nextCaseCode();
bool logEvent(int caseId, const QString &eventType, const QString &event, int evidenceId = 0, QString *error = nullptr);
bool recordReport(int caseId, const QString &format, const QString &path, QString *error = nullptr);

DashboardStats loadStats();
QList<CaseRecord> listCases(const QString &search = {}, const QString &statusFilter = {});
CaseRecord getCase(int id);
int createCase(const QString &title, const QString &investigator, const QString &description, QString *error = nullptr);
bool updateCase(int id, const QString &title, const QString &investigator, const QString &description, const QString &status, QString *error = nullptr);
bool deleteCaseWithCopies(int id, QStringList *copiesToDelete, QString *error = nullptr);

} // namespace Database
