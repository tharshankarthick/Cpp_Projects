// Bounds-checked EXIF reader for JPEG and TIFF containers.
#include "core/Evidence.h"
#include <QFile>
#include <QMap>
#include <QSet>

QStringList Evidence::exif(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    QByteArray d = file.read(256 * 1024);
    if (d.startsWith("\xff\xd8")) {
        const auto i = d.indexOf(QByteArray("Exif\0\0", 6));
        if (i < 0) return {};
        d = d.mid(i + 6);
    }
    if (d.size() < 8 || (!d.startsWith("II") && !d.startsWith("MM"))) return {};
    const bool little = d[0] == 'I';

    auto num = [&](qint64 at, int n) -> quint32 {
        if (at < 0 || at + n > d.size()) return 0;
        quint32 v = 0;
        for (int k = 0; k < n; ++k)
            v = (v << 8) | uchar(d[at + (little ? n - 1 - k : k)]);
        return v;
    };

    const QMap<int, QString> asciiNames{
        {0x010F, "Camera make"},
        {0x0110, "Camera model"},
        {0x0131, "Software"},
        {0x0132, "Date/time"},
        {0x013B, "Artist"},
        {0x8298, "Copyright"},
        {0x9003, "Original date/time"},
        {0x9004, "Digitized date/time"},
    };

    QStringList out;
    QList<qint64> directories{num(4, 4)};
    QSet<qint64> visited;

    for (int n = 0; n < directories.size() && n < 6; ++n) {
        const qint64 dir = directories[n];
        if (dir < 0 || dir + 2 > d.size() || visited.contains(dir)) continue;
        visited.insert(dir);

        const int count = qMin<int>(int(num(dir, 2)), 200);
        for (int e = 0; e < count; ++e) {
            const qint64 at = dir + 2 + qint64(e) * 12;
            if (at + 12 > d.size()) break;

            const int tag = int(num(at, 2));
            const int type = int(num(at + 2, 2));
            const quint32 length = num(at + 4, 4);

            if (tag == 0x8769) { // ExifIFD pointer
                const qint64 sub = num(at + 8, 4);
                if (sub > 0 && sub < d.size()) directories << sub;
            } else if (tag == 0x8825) { // GPSInfo IFD pointer
                out << "EXIF GPS data: present";
            } else if (tag == 0xA002 && (type == 3 || type == 4)) {
                out << QString("EXIF Pixel width: %1 px").arg(num(at + 8, type == 3 ? 2 : 4));
            } else if (tag == 0xA003 && (type == 3 || type == 4)) {
                out << QString("EXIF Pixel height: %1 px").arg(num(at + 8, type == 3 ? 2 : 4));
            } else if (tag == 0x0112 && type == 3) {
                out << QString("EXIF Orientation: %1").arg(num(at + 8, 2));
            } else if (asciiNames.contains(tag) && type == 2 && length > 0 && length < 256) {
                const qint64 valueOffset = length <= 4 ? at + 8 : qint64(num(at + 8, 4));
                if (valueOffset >= 0 && valueOffset + length <= d.size()) {
                    QByteArray raw = d.mid(valueOffset, int(length));
                    const int nul = raw.indexOf('\0');
                    if (nul >= 0) raw.truncate(nul);
                    const QString clean = QString::fromLatin1(raw).trimmed();
                    if (!clean.isEmpty())
                        out << "EXIF " + asciiNames[tag] + ": " + clean;
                }
            }
        }
    }
    return out;
}
