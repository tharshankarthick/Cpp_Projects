#pragma once
#include <QList>
#include <QMainWindow>
#include <QString>

class QButtonGroup;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QSqlQueryModel;
class QStackedWidget;
class QTableView;
class QTableWidget;
class QVBoxLayout;

namespace Theme { class IntegrityDonut; }

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(const QString &workspace, QWidget *parent = nullptr);

private:
    // Page builders (implemented in Layout.cpp)
    void buildDashboardPage(QVBoxLayout *page);
    void buildCasesPage(QVBoxLayout *page);
    void buildEvidencePage(QVBoxLayout *page);
    void buildMetadataPage(QVBoxLayout *page);
    void buildTimelinePage(QVBoxLayout *page);
    void buildReportsPage(QVBoxLayout *page);
    void buildHexPage(QVBoxLayout *page);
    void buildHashPage(QVBoxLayout *page);
    void buildSettingsPage(QVBoxLayout *page);

    // Core actions (implemented in MainWindow.cpp & Tools.cpp)
    void navigateTo(int index);
    void reloadCaseSelector(int selectId = -1);
    void refresh();
    void refreshExtras();
    void newCase();
    void editCase();
    void toggleCase();
    void deleteCase();
    void importFile();
    void importFolder();
    void verify();
    void inspect();
    void exportReport();
    void exportPdf();
    void exportManifest();
    void compareFiles();
    void hashStandaloneFile();
    void openHexFile();
    void showHex(qint64 offset);
    void searchHex(const QString &term, bool isHex);
    void saveResult(const QString &kind, const QString &detail);
    void log(int caseId, const QString &eventType, const QString &event, int evidenceId = 0);
    bool caseOpen();
    QString importPath(const QString &path, const QString &source);
    QString hashInBackground(const QString &path);
    int caseId() const;
    int selectedEvidenceId() const;
    QString selected(int column) const;
    QString activeHexPath() const;
    void updateEvidenceDetailPanel();
    void applyMetadataToPanels(const QString &workingCopy, const QString &originalPath);

    // Navigation & shell
    QString m_workspace;
    QButtonGroup *m_navGroup = nullptr;
    QList<QPushButton *> m_navButtons;
    QStackedWidget *m_pages = nullptr;
    QLabel *m_pageTitle = nullptr;
    QLabel *m_breadcrumb = nullptr;
    QComboBox *m_cases = nullptr;

    // Models
    QSqlQueryModel *m_caseModel = nullptr;
    QSqlQueryModel *m_evidenceModel = nullptr;
    QSqlQueryModel *m_timelineModel = nullptr;
    QSqlQueryModel *m_activityModel = nullptr;
    QSqlQueryModel *m_historyModel = nullptr;
    QSqlQueryModel *m_reportHistoryModel = nullptr;

    // Dashboard widgets
    QLabel *m_kpiValues[4]{};
    QLabel *m_kpiSubs[4]{};
    QProgressBar *m_bars[4]{};
    Theme::IntegrityDonut *m_donut = nullptr;
    QTableView *m_recentCasesView = nullptr;
    QTableView *m_recentActivityView = nullptr;

    // Cases widgets
    QTableView *m_casesView = nullptr;
    QLabel *m_caseInfo = nullptr;
    QLabel *m_caseStatusBadge = nullptr;

    // Evidence widgets
    QTableView *m_evidence = nullptr;
    QLabel *m_evDetailName = nullptr;
    QLabel *m_evDetailBadge = nullptr;
    QLabel *m_evDetailInfo = nullptr;

    // Metadata Analyzer widgets
    QLabel *m_metaFileTitle = nullptr;
    QLabel *m_metaStatusBadge = nullptr;
    QTableWidget *m_metaGeneral = nullptr;
    QTableWidget *m_metaTimestamps = nullptr;
    QTableWidget *m_metaExif = nullptr;
    QPlainTextEdit *m_metaAnomalies = nullptr;
    QPlainTextEdit *m_details = nullptr;

    // Timeline widgets
    QTableView *m_timeline = nullptr;

    // Hash & Integrity widgets
    QLineEdit *m_hashPathEdit = nullptr;
    QLineEdit *m_hashOutput = nullptr;
    QLabel *m_hashResultLabel = nullptr;
    QLineEdit *m_compareA = nullptr;
    QLineEdit *m_compareB = nullptr;
    QLabel *m_compareResult = nullptr;
    QTableView *m_historyView = nullptr;

    // Hex Viewer widgets
    qint64 m_offset = 0;
    QString m_externalHexPath;
    QLabel *m_hexFileInfo = nullptr;
    QLabel *m_hexOffsetLabel = nullptr;
    QPlainTextEdit *m_hex = nullptr;
    QLineEdit *m_hexJumpEdit = nullptr;

    // Reports widgets
    QLabel *m_reportCaseSummary = nullptr;
    QTableView *m_reportHistoryView = nullptr;
};
