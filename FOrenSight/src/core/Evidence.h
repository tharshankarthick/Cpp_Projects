#pragma once
#include <QString>
#include <QStringList>
#include <atomic>

namespace Evidence {

inline std::atomic_bool cancelled{false};

struct SignatureMatch {
    QString label;
    QString mimeType;
    QString expectedExtension;
    QString magicHex;
    bool matched = false;
};

struct MetadataInfo {
    QString fileName;
    QString extension;
    QString originalPath;
    QString workingCopyPath;
    qint64 sizeBytes = 0;
    QString sizeFormatted;
    bool originalExists = false;

    // Filesystem-derived timestamps (distinct from embedded metadata)
    QString fsCreated;
    QString fsModified;
    QString fsLastRead;

    // File type & magic signature verification
    QString magicLabel;
    QString magicHex;
    QString mimeFromContent;
    QString mimeFromExtension;
    QString expectedExtension;
    bool extensionMismatch = false;
    QStringList anomalies;

    // Embedded metadata (EXIF for JPEG/TIFF)
    QStringList exifEntries;
    QString embeddedDateTime;
    bool hasGps = false;
};

QStringList exif(const QString &path);
QString sha256(const QString &path); // empty on read failure or cancel
QString sha256(const QString &path, QString *error);
QString makeCopy(const QString &original, const QString &dir, QString *hash, QString *error);
qint64 find(const QString &path, const QByteArray &needle, qint64 from); // -1 = none
QString csv(QString field); // quoted, formula-injection safe
QString formatSize(qint64 bytes);
SignatureMatch detectSignature(const QString &path);
MetadataInfo analyzeMetadata(const QString &workingCopyPath, const QString &originalPath);
QString formatMetadataText(const MetadataInfo &info);

} // namespace Evidence
