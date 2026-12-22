#include "core/Evidence.h"
#include "database/Database.h"
#include "reports/Report.h"
#include "ui/MainWindow.h"
#include <QtWidgets>
#include <QTest>

class TestUi : public QObject {
    Q_OBJECT
private slots:
    void fullWorkflow() {
        QTemporaryDir dir;
        QFile f(dir.filePath("sample.txt"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("hello forensight evidence");
        f.close();

        QString hash, error;
        const QString copy = Evidence::makeCopy(f.fileName(), dir.filePath("w"), &hash, &error);
        QVERIFY2(!copy.isEmpty(), qPrintable(error));

        QVERIFY2(Database::open(":memory:", &error), qPrintable(error));
        const int cid = Database::createCase("Sample Investigation", "Test Investigator", "Automated UI verification", &error);
        QVERIFY2(cid > 0, qPrintable(error));
        QVERIFY2(Database::run(
                     "INSERT INTO evidence(case_id,original,copy,size,type,source,sha256) "
                     "VALUES(?,?,?,?,?,?,?)",
                     {cid, f.fileName(), copy, f.size(), "text/plain", "unit test", hash}, &error),
                 qPrintable(error));

        MainWindow w(dir.filePath("w"));
        w.resize(1280, 800);
        w.show();

        auto click = [&](const QString &text) {
            for (auto *b : w.findChildren<QPushButton *>()) {
                if (b->text().trimmed() == text) {
                    b->click();
                    return true;
                }
            }
            return false;
        };

        auto *navGroup = w.findChild<QButtonGroup *>();
        QVERIFY(navGroup);
        for (int i = 0; i < 9; ++i) {
            auto *btn = navGroup->button(i);
            QVERIFY(btn);
            btn->click();
        }

        // Capture dashboard screenshot
        navGroup->button(0)->click();
        QTest::qWait(100);
        w.grab().save("dashboard.png");

        // Navigate to Evidence Manager and select row 0
        navGroup->button(2)->click();
        QTableView *evidence = nullptr;
        for (auto *t : w.findChildren<QTableView *>()) {
            if (t->model() && t->model()->headerData(0, Qt::Horizontal).toString() == "Original File") {
                evidence = t;
                break;
            }
        }
        QVERIFY(evidence);
        evidence->selectRow(0);

        // Analyze selected -> jumps to Metadata Analyzer (page index 4)
        QVERIFY(click("Analyze Selected"));
        QCOMPARE(navGroup->checkedId(), 4);

        // Verify hash
        navGroup->button(2)->click();
        QTimer::singleShot(400, [] {
            if (auto *m = QApplication::activeModalWidget()) m->close();
        });
        QVERIFY(click("Verify Hash"));
        QTRY_COMPARE(evidence->model()->index(0, 6).data().toString(), QString("MATCH"));

        // Export CSV, PDF, and Manifest
        QVERIFY2(Report::csv(cid, dir.filePath("r.csv"), &error), qPrintable(error));
        QVERIFY2(Report::pdf(cid, dir.filePath("r.pdf"), &error), qPrintable(error));
        QVERIFY2(Report::manifest(cid, dir.filePath("r.sha256"), &error), qPrintable(error));

        QFile csv(dir.filePath("r.csv")), pdf(dir.filePath("r.pdf")), man(dir.filePath("r.sha256"));
        QVERIFY(csv.open(QIODevice::ReadOnly) && pdf.open(QIODevice::ReadOnly) && man.open(QIODevice::ReadOnly));
        QVERIFY(csv.readAll().contains(hash.toLatin1()));
        QVERIFY(pdf.read(4) == "%PDF");
        QVERIFY(man.readAll().contains(hash.toLatin1()));

        // Hex Viewer page + search
        navGroup->button(6)->click();
        QVERIFY(click("Next 4 KB ▶"));
        for (auto *edit : w.findChildren<QLineEdit *>()) {
            if (edit->placeholderText().startsWith("Search ASCII text")) {
                edit->setText("forensight");
                break;
            }
        }
        QVERIFY(click("Find Next"));

        // Case deletion removes working copy, keeps original
        navGroup->button(1)->click();
        QTimer::singleShot(400, [] {
            if (auto *d = qobject_cast<QInputDialog *>(QApplication::activeModalWidget())) {
                d->setTextValue("DELETE");
                d->accept();
            }
        });
        QVERIFY(click("Delete Case"));
        QTRY_COMPARE(evidence->model()->rowCount(), 0);
        QVERIFY(!QFile::exists(copy));
        QVERIFY(f.exists());
    }
};

QTEST_MAIN(TestUi)
#include "test_ui.moc"
