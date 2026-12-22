#pragma once
#include <QString>

namespace Report {
bool csv(int caseId, const QString &path, QString *error);
bool pdf(int caseId, const QString &path, QString *error);
bool manifest(int caseId, const QString &path, QString *error);
}
