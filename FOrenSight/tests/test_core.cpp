#include "core/Evidence.h"
#include "database/Database.h"
#include "reports/Report.h"
#include <QTemporaryDir>
#include <QTest>

class TestCore : public QObject {
    Q_OBJECT
private slots:
    void copyKeepsHashAndKnownVector() {
        QTemporaryDir dir;
        QFile f(dir.filePath("a.txt"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("abc");
        f.close();
        QString hash, error;
        const QString copy = Evidence::makeCopy(f.fileName(), dir.filePath("w"), &hash, &error);
        QVERIFY2(!copy.isEmpty(), qPrintable(error));
        // NIST SHA-256 test vector for "abc"
        QCOMPARE(hash, QString("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
        QCOMPARE(Evidence::sha256(copy), hash);
    }

    void emptyFileVector() {
        QTemporaryDir dir;
        QFile f(dir.filePath("empty.bin"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.close();
        QCOMPARE(Evidence::sha256(f.fileName()),
                 QString("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    }

    void missingFile() {
        QVERIFY(Evidence::sha256("nonexistent_forensight_path.bin").isEmpty());
    }

    void findAcrossChunks() {
        QTemporaryDir dir;
        QFile f(dir.filePath("b"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QByteArray((1 << 20) - 2, 'x') + "NEEDLE");
        f.close();
        QCOMPARE(Evidence::find(f.fileName(), "NEEDLE", 0), qint64((1 << 20) - 2));
        QCOMPARE(Evidence::find(f.fileName(), "absent", 0), qint64(-1));
    }

    void signatureAndMismatchDetection() {
        QTemporaryDir dir;
        QFile fakeTxt(dir.filePath("disguised.txt"));
        QVERIFY(fakeTxt.open(QIODevice::WriteOnly));
        fakeTxt.write(QByteArray::fromHex("89504e470d0a1a0a0000000d49484452"));
        fakeTxt.close();

        const auto sig = Evidence::detectSignature(fakeTxt.fileName());
        QVERIFY(sig.matched);
        QCOMPARE(sig.expectedExtension, QString("png"));

        const auto meta = Evidence::analyzeMetadata(fakeTxt.fileName(), fakeTxt.fileName());
        QVERIFY(meta.extensionMismatch);
        QVERIFY(!meta.anomalies.isEmpty());
    }

    void exifMake() {
        QTemporaryDir dir;
        QFile f(dir.filePath("t.tif"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QByteArray::fromHex("49492a0008000000" "0100" "0f01020004000000" "41424300" "00000000"));
        f.close();
        QCOMPARE(Evidence::exif(f.fileName()), QStringList{"EXIF Camera make: ABC"});
    }

    void csvSafe() {
        QCOMPARE(Evidence::csv("=1"), QString("\"'=1\""));
        QCOMPARE(Evidence::csv("+SUM(A1)"), QString("\"'+SUM(A1)\""));
        QCOMPARE(Evidence::csv("plain"), QString("\"plain\""));
    }

    void databaseCrudAndForeignKeys() {
        QString error;
        QVERIFY(Database::open(":memory:", &error));
        QVERIFY(!Database::run("INSERT INTO audit_logs(case_id,event) VALUES(?,?)", {99, "x"}, &error));

        const int id = Database::createCase("USB Investigation", "Analyst A", "Initial triage", &error);
        QVERIFY2(id > 0, qPrintable(error));

        const auto c = Database::getCase(id);
        QVERIFY(c.caseCode.startsWith("FS-"));
        QCOMPARE(c.title, QString("USB Investigation"));
        QCOMPARE(c.status, QString("open"));

        QVERIFY(Database::updateCase(id, "USB Investigation Updated", "Analyst B", "Closed review", "closed", &error));
        const auto c2 = Database::getCase(id);
        QCOMPARE(c2.title, QString("USB Investigation Updated"));
        QCOMPARE(c2.status, QString("closed"));

        const auto stats = Database::loadStats();
        QCOMPARE(stats.totalCases, 1);
        QCOMPARE(stats.openCases, 0);

        QStringList copies;
        QVERIFY(Database::deleteCaseWithCopies(id, &copies, &error));
        QCOMPARE(Database::loadStats().totalCases, 0);
    }
};

QTEST_GUILESS_MAIN(TestCore)
#include "test_core.moc"
