#include "core/Evidence.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QUuid>

QString Evidence::sha256(const QString &path)
{
    return sha256(path, nullptr);
}

QString Evidence::sha256(const QString &path, QString *error)
{
    QFile file(path);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = file.errorString();
        return {};
    }
    while (!file.atEnd()) {
        const QByteArray chunk = file.read(1 << 20);
        if (cancelled) {
            if (error) *error = "Operation cancelled.";
            return {};
        }
        if (chunk.isEmpty() && file.error() != QFileDevice::NoError) {
            if (error) *error = file.errorString();
            return {};
        }
        hash.addData(chunk);
    }
    return QString::fromLatin1(hash.result().toHex());
}

QString Evidence::makeCopy(const QString &original, const QString &dir, QString *hash, QString *error)
{
    QString hashErr;
    *hash = sha256(original, &hashErr);
    if (hash->isEmpty()) {
        if (error) *error = hashErr.isEmpty() ? "Cannot read the original file." : "Cannot read original: " + hashErr;
        return {};
    }
    if (!QDir().mkpath(dir)) {
        if (error) *error = "Could not create evidence workspace directory.";
        return {};
    }
    const QString safeName = QFileInfo(original).fileName().replace(QChar('/'), '_').replace(QChar('\\'), '_');
    const QString copy = dir + "/" + QUuid::createUuid().toString(QUuid::WithoutBraces) + "_" + safeName;
    if (!QFile::copy(original, copy)) {
        if (error) *error = "Could not create the working copy.";
        return {};
    }
    const QString copyHash = sha256(copy, &hashErr);
    if (copyHash != *hash) {
        QFile::remove(copy);
        if (error) *error = copyHash.isEmpty() ? "Failed to verify copy: " + hashErr
                                               : "Hash mismatch: the copy differs from the original.";
        return {};
    }
    QFile::setPermissions(copy, QFileDevice::ReadOwner);
    return copy;
}

QString Evidence::csv(QString field)
{
    if (!field.isEmpty() && QString("=+-@\t\r").contains(field.at(0)))
        field.prepend('\''); // blocks spreadsheet formula injection
    field.replace("\"", "\"\"");
    return "\"" + field + "\"";
}

qint64 Evidence::find(const QString &path, const QByteArray &needle, qint64 from)
{
    QFile file(path);
    if (needle.isEmpty() || !file.open(QIODevice::ReadOnly) || !file.seek(from)) return -1;
    QByteArray buffer;
    qint64 start = from;
    while (true) {
        if (cancelled) return -1;
        const QByteArray chunk = file.read(1 << 20);
        if (chunk.isEmpty()) return -1;
        buffer += chunk;
        const auto i = buffer.indexOf(needle);
        if (i >= 0) return start + i;
        const auto drop = qMax<qint64>(0, buffer.size() - needle.size() + 1);
        buffer.remove(0, drop);
        start += drop;
    }
}

QString Evidence::formatSize(qint64 bytes)
{
    if (bytes < 0) return "Unknown";
    if (bytes < 1024) return QString::number(bytes) + " B";
    const double kb = bytes / 1024.0;
    if (kb < 1024.0) return QString::number(kb, 'f', 1) + " KB";
    const double mb = kb / 1024.0;
    if (mb < 1024.0) return QString::number(mb, 'f', 2) + " MB";
    return QString::number(mb / 1024.0, 'f', 2) + " GB";
}

Evidence::SignatureMatch Evidence::detectSignature(const QString &path)
{
    SignatureMatch res;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        res.label = "Unreadable";
        return res;
    }
    const QByteArray head = f.read(64);
    if (head.isEmpty()) {
        res.label = "Empty file (0 bytes)";
        res.mimeType = "application/x-empty";
        return res;
    }
    res.magicHex = QString::fromLatin1(head.left(qMin<int>(16, head.size())).toHex(' ').toUpper());

    struct Sig { const char *hex; int offset; const char *label; const char *mime; const char *ext; };
    static const Sig kSigs[] = {
        {"89504e470d0a1a0a", 0, "PNG Image",              "image/png",                       "png"},
        {"ffd8ff",           0, "JPEG Image",             "image/jpeg",                      "jpg"},
        {"474946383761",     0, "GIF Image (87a)",        "image/gif",                       "gif"},
        {"474946383961",     0, "GIF Image (89a)",        "image/gif",                       "gif"},
        {"424d",             0, "BMP Image",              "image/bmp",                       "bmp"},
        {"49492a00",         0, "TIFF Image (LE)",        "image/tiff",                      "tif"},
        {"4d4d002a",         0, "TIFF Image (BE)",        "image/tiff",                      "tif"},
        {"255044462d",       0, "PDF Document",           "application/pdf",                 "pdf"},
        {"504b0304",         0, "ZIP / Office Container", "application/zip",                 "zip"},
        {"504b0506",         0, "ZIP Archive (empty)",    "application/zip",                 "zip"},
        {"377abcaf271c",     0, "7-Zip Archive",          "application/x-7z-compressed",     "7z"},
        {"526172211a07",     0, "RAR Archive",            "application/vnd.rar",             "rar"},
        {"1f8b08",           0, "GZIP Archive",           "application/gzip",                "gz"},
        {"53514c69746520666f726d6174203300", 0, "SQLite 3 Database", "application/vnd.sqlite3", "db"},
        {"4d5a",             0, "Windows PE Executable",  "application/x-msdownload",        "exe"},
        {"7f454c46",         0, "ELF Executable",         "application/x-elf",               "elf"},
        {"494433",           0, "MP3 Audio (ID3)",        "audio/mpeg",                      "mp3"},
        {"4f676753",         0, "OGG Media Container",    "audio/ogg",                       "ogg"},
        {"664c6143",         0, "FLAC Audio",             "audio/flac",                      "flac"},
        {"66747970",         4, "ISO Base Media (MP4/MOV)", "video/mp4",                     "mp4"},
        {"d0cf11e0a1b11ae1", 0, "OLE2 Compound Document", "application/x-ole-storage",       "doc"},
    };
    for (const Sig &s : kSigs) {
        const QByteArray pattern = QByteArray::fromHex(s.hex);
        if (head.size() >= s.offset + pattern.size()
            && head.mid(s.offset, pattern.size()) == pattern) {
            res.label = QString::fromLatin1(s.label);
            res.mimeType = QString::fromLatin1(s.mime);
            res.expectedExtension = QString::fromLatin1(s.ext);
            res.matched = true;
            return res;
        }
    }
    if (head.size() >= 12 && head.left(4) == "RIFF") {
        const QByteArray kind = head.mid(8, 4);
        if (kind == "WAVE") { res = {"WAV Audio", "audio/wav", "wav", res.magicHex, true}; return res; }
        if (kind == "AVI ") { res = {"AVI Video", "video/x-msvideo", "avi", res.magicHex, true}; return res; }
        if (kind == "WEBP") { res = {"WebP Image", "image/webp", "webp", res.magicHex, true}; return res; }
    }
    const QMimeDatabase mimeDb;
    const QMimeType guessed = mimeDb.mimeTypeForFile(path, QMimeDatabase::MatchContent);
    res.mimeType = guessed.name();
    res.label = guessed.comment().isEmpty() ? guessed.name() : guessed.comment();
    return res;
}

static bool extensionsCompatible(const QString &ext, const QString &expected)
{
    if (ext.isEmpty() || expected.isEmpty()) return true;
    if (ext == expected) return true;
    static const QList<QStringList> groups{
        {"jpg", "jpeg", "jpe", "jfif"},
        {"tif", "tiff"},
        {"zip", "docx", "xlsx", "pptx", "odt", "ods", "jar", "apk", "epub"},
        {"exe", "dll", "sys", "scr", "ocx"},
        {"db", "sqlite", "sqlite3"},
        {"doc", "xls", "ppt", "msi"},
        {"mp4", "m4v", "m4a", "mov"},
    };
    for (const auto &g : groups)
        if (g.contains(ext) && g.contains(expected)) return true;
    return false;
}

Evidence::MetadataInfo Evidence::analyzeMetadata(const QString &workingCopyPath, const QString &originalPath)
{
    MetadataInfo info;
    const QFileInfo origInfo(originalPath);
    const QFileInfo copyInfo(workingCopyPath);

    info.fileName = origInfo.fileName().isEmpty() ? copyInfo.fileName() : origInfo.fileName();
    info.extension = origInfo.suffix().toLower();
    info.originalPath = originalPath;
    info.workingCopyPath = workingCopyPath;
    info.sizeBytes = copyInfo.exists() ? copyInfo.size() : origInfo.size();
    info.sizeFormatted = formatSize(info.sizeBytes);
    info.originalExists = origInfo.exists();

    const QFileInfo &tsInfo = origInfo.exists() ? origInfo : copyInfo;
    if (tsInfo.exists()) {
        const auto fmt = [](const QDateTime &dt) {
            return dt.isValid() ? dt.toUTC().toString("yyyy-MM-dd HH:mm:ss 'UTC'") : QString("Unavailable");
        };
        info.fsCreated = fmt(tsInfo.birthTime());
        info.fsModified = fmt(tsInfo.lastModified());
        info.fsLastRead = fmt(tsInfo.lastRead());
    } else {
        info.fsCreated = info.fsModified = info.fsLastRead = "Unavailable";
    }

    const SignatureMatch sig = detectSignature(workingCopyPath);
    info.magicLabel = sig.label;
    info.magicHex = sig.magicHex;
    info.expectedExtension = sig.expectedExtension;

    const QMimeDatabase mimeDb;
    info.mimeFromContent = mimeDb.mimeTypeForFile(workingCopyPath, QMimeDatabase::MatchContent).name();
    info.mimeFromExtension = mimeDb.mimeTypeForFile(info.fileName, QMimeDatabase::MatchExtension).name();

    if (sig.matched && !info.extension.isEmpty() && !extensionsCompatible(info.extension, sig.expectedExtension)) {
        info.extensionMismatch = true;
        info.anomalies << QString("Extension '.%1' does not match file signature (%2, typically '.%3').")
                              .arg(info.extension, sig.label, sig.expectedExtension);
    } else if (!info.mimeFromExtension.isEmpty() && !info.mimeFromContent.isEmpty()
               && info.mimeFromExtension != "application/octet-stream"
               && info.mimeFromContent != "application/octet-stream"
               && info.mimeFromExtension != info.mimeFromContent
               && !extensionsCompatible(info.extension, sig.expectedExtension)) {
        info.extensionMismatch = true;
        info.anomalies << QString("Content MIME (%1) differs from extension MIME (%2).")
                              .arg(info.mimeFromContent, info.mimeFromExtension);
    }

    if (info.sizeBytes == 0)
        info.anomalies << "File is 0 bytes (empty file).";
    if (!info.originalExists)
        info.anomalies << "Original source path is no longer accessible on disk; metadata read from working copy.";

    info.exifEntries = exif(workingCopyPath);
    for (const QString &entry : info.exifEntries) {
        if (entry.contains("GPS data: present", Qt::CaseInsensitive)) {
            info.hasGps = true;
            info.anomalies << "Embedded EXIF GPS block detected (may contain location metadata).";
        }
        if (entry.startsWith("EXIF Original date/time:"))
            info.embeddedDateTime = entry.mid(QString("EXIF Original date/time:").size()).trimmed();
        else if (info.embeddedDateTime.isEmpty() && entry.startsWith("EXIF Date/time:"))
            info.embeddedDateTime = entry.mid(QString("EXIF Date/time:").size()).trimmed();
    }

    return info;
}

QString Evidence::formatMetadataText(const MetadataInfo &info)
{
    QStringList lines;
    lines << "File Name: " + info.fileName;
    lines << "Extension: " + (info.extension.isEmpty() ? "(none)" : "." + info.extension);
    lines << "Size: " + info.sizeFormatted + " (" + QString::number(info.sizeBytes) + " bytes)";
    lines << "File Signature: " + info.magicLabel + (info.magicHex.isEmpty() ? "" : " [" + info.magicHex + "]");
    lines << "MIME (content): " + info.mimeFromContent;
    lines << "MIME (extension): " + info.mimeFromExtension;
    lines << "Extension Match: " + QString(info.extensionMismatch ? "MISMATCH - review manually" : "Consistent");
    lines << "Filesystem Created (UTC): " + info.fsCreated;
    lines << "Filesystem Modified (UTC): " + info.fsModified;
    lines << "Filesystem Accessed (UTC): " + info.fsLastRead;
    if (!info.embeddedDateTime.isEmpty())
        lines << "Embedded EXIF Date/Time: " + info.embeddedDateTime;
    for (const QString &e : info.exifEntries) lines << e;
    for (const QString &a : info.anomalies) lines << "ANOMALY: " + a;
    return lines.join('\n');
}
