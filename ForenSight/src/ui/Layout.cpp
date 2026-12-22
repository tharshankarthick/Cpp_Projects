// Redesigned ForenSight UI shell and all module pages.
#include "ui/MainWindow.h"
#include "ui/Theme.h"
#include "core/Evidence.h"
#include <QtWidgets>
#include <QSqlQuery>
#include <QSqlQueryModel>

namespace {

enum PageIndex {
    PageDashboard = 0,
    PageCases,
    PageEvidence,
    PageTimeline,
    PageMetadata,
    PageHash,
    PageHex,
    PageReports,
    PageSettings,
};

QFrame *makeCard(QWidget *parent = nullptr)
{
    auto *f = new QFrame(parent);
    f->setObjectName("card");
    return f;
}

QTableView *makeTable(QSqlQueryModel *model)
{
    auto *t = new QTableView;
    t->setModel(model);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setAlternatingRowColors(true);
    t->setShowGrid(false);
    t->setSortingEnabled(false);
    t->verticalHeader()->hide();
    t->verticalHeader()->setDefaultSectionSize(32);
    t->horizontalHeader()->setStretchLastSection(true);
    t->horizontalHeader()->setHighlightSections(false);
    t->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    return t;
}

QTableWidget *makeKeyValueTable(const QString &col1 = "Field", const QString &col2 = "Value")
{
    auto *t = new QTableWidget(0, 2);
    t->setHorizontalHeaderLabels({col1, col2});
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setAlternatingRowColors(true);
    t->setShowGrid(false);
    t->verticalHeader()->hide();
    t->verticalHeader()->setDefaultSectionSize(28);
    t->horizontalHeader()->setStretchLastSection(true);
    t->horizontalHeader()->setHighlightSections(false);
    t->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    t->setColumnWidth(0, 210);
    return t;
}

QPushButton *makeButton(const QString &text, const QString &objectName = {}, QObject *ctx = nullptr, std::function<void()> onClick = nullptr)
{
    auto *b = new QPushButton(text);
    if (!objectName.isEmpty()) b->setObjectName(objectName);
    b->setCursor(Qt::PointingHandCursor);
    if (ctx && onClick) QObject::connect(b, &QPushButton::clicked, ctx, std::move(onClick));
    return b;
}

void addSearchBar(QVBoxLayout *parent, QTableView *view, const QString &placeholder,
                  const QStringList &filterItems = {}, int filterColumn = -1)
{
    auto *bar = new QHBoxLayout;
    bar->setSpacing(10);
    auto *search = new QLineEdit;
    search->setPlaceholderText(placeholder);
    search->setClearButtonEnabled(true);
    bar->addWidget(search, 1);

    auto *filter = new QComboBox;
    filter->addItem("All");
    filter->addItems(filterItems);
    filter->setMinimumWidth(140);
    filter->setVisible(!filterItems.isEmpty());
    bar->addWidget(filter);

    parent->addLayout(bar);

    auto apply = [search, view, filter, filterColumn] {
        auto *m = view->model();
        if (!m) return;
        while (m->canFetchMore({})) m->fetchMore({});
        const QString needle = search->text();
        const int cols = m->columnCount();
        const int targetCol = (filterColumn >= 0 && filterColumn < cols) ? filterColumn : (cols - 1);
        for (int r = 0; r < m->rowCount(); ++r) {
            bool match = needle.isEmpty();
            if (!match) {
                for (int c = 0; c < cols; ++c) {
                    if (m->index(r, c).data().toString().contains(needle, Qt::CaseInsensitive)) {
                        match = true;
                        break;
                    }
                }
            }
            if (match && filter->currentIndex() > 0 && targetCol >= 0) {
                const QString cell = m->index(r, targetCol).data().toString();
                match = cell.compare(filter->currentText(), Qt::CaseInsensitive) == 0;
            }
            view->setRowHidden(r, !match);
        }
    };

    QObject::connect(search, &QLineEdit::textChanged, view, apply);
    QObject::connect(filter, &QComboBox::currentTextChanged, view, apply);
    if (view->model())
        QObject::connect(view->model(), &QAbstractItemModel::modelReset, view, apply);
}

QWidget *createBrandLogo(QWidget *parent)
{
    auto *box = new QWidget(parent);
    auto *row = new QHBoxLayout(box);
    row->setContentsMargins(16, 18, 16, 14);
    row->setSpacing(10);

    auto *iconLbl = new QLabel;
    iconLbl->setFixedSize(36, 36);
    QPixmap pm(36, 36);
    pm.fill(Qt::transparent);
    {
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        // Shield-lens emblem
        p.setBrush(QColor(Theme::Accent));
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(0, 0, 36, 36, 9, 9);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor("#0B1120"), 2.6));
        p.drawEllipse(QRectF(9, 8, 14, 14));
        p.drawLine(QPointF(21, 20), QPointF(27, 26));
        p.setPen(QPen(QColor("#E0F2FE"), 1.6));
        p.drawLine(QPointF(13, 15), QPointF(19, 15));
        p.drawLine(QPointF(16, 12), QPointF(16, 18));
    }
    iconLbl->setPixmap(pm);

    auto *textCol = new QVBoxLayout;
    textCol->setSpacing(1);
    auto *name = new QLabel("FORENSIGHT");
    name->setObjectName("brandTitle");
    auto *sub = new QLabel("Digital Forensics");
    sub->setObjectName("brandSub");
    textCol->addWidget(name);
    textCol->addWidget(sub);

    row->addWidget(iconLbl);
    row->addLayout(textCol);
    row->addStretch();
    return box;
}

} // namespace

MainWindow::MainWindow(const QString &workspace, QWidget *parent)
    : QMainWindow(parent), m_workspace(workspace)
{
    m_caseModel = new QSqlQueryModel(this);
    m_evidenceModel = new QSqlQueryModel(this);
    m_timelineModel = new QSqlQueryModel(this);
    m_activityModel = new QSqlQueryModel(this);
    m_historyModel = new QSqlQueryModel(this);
    m_reportHistoryModel = new QSqlQueryModel(this);

    auto *root = new QWidget;
    root->setObjectName("root");
    auto *rootLayout = new QHBoxLayout(root);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // ── Sidebar ───────────────────────────────────────────────────────────────
    auto *sidebar = new QWidget;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(232);
    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(0, 0, 0, 12);
    sideLayout->setSpacing(0);
    sideLayout->addWidget(createBrandLogo(sidebar));

    auto *divider = new QFrame;
    divider->setObjectName("divider");
    sideLayout->addWidget(divider);

    m_navGroup = new QButtonGroup(this);
    m_navGroup->setExclusive(true);

    struct NavEntry { const char *section; int index; const char *label; QStyle::StandardPixmap icon; };
    static const NavEntry kNav[] = {
        {"OVERVIEW",       PageDashboard, "Dashboard",              QStyle::SP_ComputerIcon},
        {"INVESTIGATION",  PageCases,     "Case Management",        QStyle::SP_DirIcon},
        {nullptr,          PageEvidence,  "Evidence Manager",       QStyle::SP_FileIcon},
        {nullptr,          PageTimeline,  "Investigation Timeline", QStyle::SP_BrowserReload},
        {"ANALYSIS TOOLS", PageMetadata,  "Metadata Analyzer",      QStyle::SP_FileDialogContentsView},
        {nullptr,          PageHash,      "Hash && Integrity",      QStyle::SP_DialogApplyButton},
        {nullptr,          PageHex,       "Hex Viewer",             QStyle::SP_FileDialogDetailedView},
        {"OUTPUT",         PageReports,   "Reports",                QStyle::SP_DialogSaveButton},
        {"SYSTEM",         PageSettings,  "Settings",               QStyle::SP_FileDialogListView},
    };

    for (const NavEntry &e : kNav) {
        if (e.section) {
            auto *sec = new QLabel(QString::fromLatin1(e.section));
            sec->setObjectName("navSection");
            sideLayout->addWidget(sec);
        }
        auto *btn = new QPushButton(style()->standardIcon(e.icon), "  " + QString::fromLatin1(e.label));
        btn->setObjectName("navItem");
        btn->setCheckable(true);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setIconSize(QSize(16, 16));
        m_navGroup->addButton(btn, e.index);
        m_navButtons.append(btn);
        sideLayout->addWidget(btn);
    }

    sideLayout->addStretch();
    auto *tagline = new QLabel("Every Byte Tells a Story.");
    tagline->setObjectName("muted");
    tagline->setStyleSheet("padding: 8px 16px; color: #475569; font-style: italic;");
    sideLayout->addWidget(tagline);

    // ── Main Content Area ─────────────────────────────────────────────────────
    auto *right = new QWidget;
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    // Top bar
    auto *topbar = new QWidget;
    topbar->setObjectName("topbar");
    topbar->setFixedHeight(64);
    auto *topLayout = new QHBoxLayout(topbar);
    topLayout->setContentsMargins(24, 0, 20, 0);
    topLayout->setSpacing(12);

    auto *titleStack = new QVBoxLayout;
    titleStack->setSpacing(0);
    m_breadcrumb = new QLabel("ForenSight  /  Overview");
    m_breadcrumb->setObjectName("breadcrumb");
    m_pageTitle = new QLabel("Dashboard");
    m_pageTitle->setObjectName("pageTitle");
    titleStack->addWidget(m_breadcrumb);
    titleStack->addWidget(m_pageTitle);
    topLayout->addLayout(titleStack);
    topLayout->addStretch();

    auto *caseLbl = new QLabel("Active Case:");
    caseLbl->setObjectName("muted");
    m_cases = new QComboBox;
    m_cases->setMinimumWidth(250);
    m_cases->setMaximumWidth(340);
    topLayout->addWidget(caseLbl);
    topLayout->addWidget(m_cases);

    auto *settingsBtn = makeButton("Settings", "ghost", this, [this] { navigateTo(PageSettings); });
    settingsBtn->setIcon(style()->standardIcon(QStyle::SP_FileDialogListView));
    topLayout->addWidget(settingsBtn);

    rightLayout->addWidget(topbar);

    // Stacked Pages
    auto *pageHost = new QWidget;
    pageHost->setObjectName("pageHost");
    auto *hostLayout = new QVBoxLayout(pageHost);
    hostLayout->setContentsMargins(0, 0, 0, 0);

    m_pages = new QStackedWidget;
    auto makePage = [&](auto builder) {
        auto *w = new QWidget;
        auto *l = new QVBoxLayout(w);
        l->setContentsMargins(24, 20, 24, 20);
        l->setSpacing(16);
        (this->*builder)(l);
        m_pages->addWidget(w);
    };

    makePage(&MainWindow::buildDashboardPage);
    makePage(&MainWindow::buildCasesPage);
    makePage(&MainWindow::buildEvidencePage);
    makePage(&MainWindow::buildTimelinePage);
    makePage(&MainWindow::buildMetadataPage);
    makePage(&MainWindow::buildHashPage);
    makePage(&MainWindow::buildHexPage);
    makePage(&MainWindow::buildReportsPage);
    makePage(&MainWindow::buildSettingsPage);

    hostLayout->addWidget(m_pages);
    rightLayout->addWidget(pageHost, 1);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(right, 1);
    setCentralWidget(root);

    setStyleSheet(Theme::stylesheet());
    setWindowTitle("ForenSight — Digital Forensics Toolkit");
    resize(1280, 800);
    setMinimumSize(1024, 680);

    statusBar()->showMessage("Ready  •  Read-only evidence inspection enabled");

    connect(m_navGroup, &QButtonGroup::idClicked, this, &MainWindow::navigateTo);
    connect(m_cases, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
    connect(m_evidence->selectionModel(), &QItemSelectionModel::currentRowChanged, this, [this] {
        updateEvidenceDetailPanel();
        m_externalHexPath.clear();
        showHex(0);
    });

    navigateTo(PageDashboard);
    reloadCaseSelector();
    refresh();
}

void MainWindow::navigateTo(int index)
{
    if (index < 0 || index >= m_pages->count()) return;
    m_pages->setCurrentIndex(index);
    if (auto *b = m_navGroup->button(index)) {
        b->setChecked(true);
        const QString name = b->text().trimmed().replace("&&", "&");
        m_pageTitle->setText(name);
        static const char *kGroups[] = {
            "Overview", "Investigation", "Investigation", "Investigation",
            "Analysis Tools", "Analysis Tools", "Analysis Tools", "Output", "System"
        };
        m_breadcrumb->setText(QString("ForenSight  /  %1  /  %2").arg(kGroups[index], name));
    }
}

void MainWindow::buildDashboardPage(QVBoxLayout *page)
{
    // Hero welcome row
    auto *hero = new QHBoxLayout;
    auto *heroText = new QVBoxLayout;
    heroText->setSpacing(3);
    auto *welcome = new QLabel("Investigation Dashboard");
    welcome->setObjectName("heroTitle");
    auto *sub = new QLabel("Centralized digital evidence workspace — live statistics from your SQLite database.");
    sub->setObjectName("muted");
    heroText->addWidget(welcome);
    heroText->addWidget(sub);
    hero->addLayout(heroText);
    hero->addStretch();
    hero->addWidget(makeButton("+ New Investigation", "primary", this, [this] { newCase(); }));
    hero->addWidget(makeButton("Import Evidence", "teal", this, [this] { navigateTo(PageEvidence); importFile(); }));
    page->addLayout(hero);

    // 4 KPI Cards
    auto *kpiRow = new QHBoxLayout;
    kpiRow->setSpacing(14);
    const QStringList titles{"Total Cases", "Evidence Files", "Analyses Run", "Integrity Checks"};
    const QStringList accentColors{Theme::Accent, Theme::Teal, "#818CF8", Theme::Success};
    for (int i = 0; i < 4; ++i) {
        auto *card = makeCard();
        card->setStyleSheet(QString("QFrame#card { background:#172235; border:1px solid #263348; "
                                    "border-top:3px solid %1; border-radius:10px; }").arg(accentColors[i]));
        auto *cl = new QVBoxLayout(card);
        cl->setContentsMargins(18, 16, 18, 14);
        cl->setSpacing(4);
        auto *lbl = new QLabel(titles[i]);
        lbl->setObjectName("kpiLabel");
        m_kpiValues[i] = new QLabel("0");
        m_kpiValues[i]->setObjectName("kpiValue");
        m_kpiSubs[i] = new QLabel("");
        m_kpiSubs[i]->setObjectName("kpiSub");
        cl->addWidget(lbl);
        cl->addWidget(m_kpiValues[i]);
        cl->addWidget(m_kpiSubs[i]);
        kpiRow->addWidget(card, 1);
    }
    page->addLayout(kpiRow);

    // Middle Row: Integrity Overview + Quick Actions
    auto *midRow = new QHBoxLayout;
    midRow->setSpacing(14);

    auto *integrityCard = makeCard();
    auto *intLayout = new QVBoxLayout(integrityCard);
    intLayout->setContentsMargins(18, 16, 18, 16);
    intLayout->setSpacing(10);
    auto *intTitle = new QLabel("Evidence Integrity Overview");
    intTitle->setObjectName("sectionTitle");
    intLayout->addWidget(intTitle);

    auto *chartRow = new QHBoxLayout;
    chartRow->setSpacing(18);
    m_donut = new Theme::IntegrityDonut;
    chartRow->addWidget(m_donut);

    auto *barsCol = new QVBoxLayout;
    barsCol->setSpacing(8);
    const char *barIds[] = {"barMatch", "barMismatch", "barUnreadable", "barPending"};
    for (int i = 0; i < 4; ++i) {
        m_bars[i] = new QProgressBar;
        m_bars[i]->setObjectName(barIds[i]);
        m_bars[i]->setMinimumWidth(200);
        barsCol->addWidget(m_bars[i]);
    }
    chartRow->addLayout(barsCol, 1);
    intLayout->addLayout(chartRow);
    midRow->addWidget(integrityCard, 3);

    auto *qaCard = makeCard();
    auto *qaLayout = new QVBoxLayout(qaCard);
    qaLayout->setContentsMargins(18, 16, 18, 16);
    qaLayout->setSpacing(8);
    auto *qaTitle = new QLabel("Quick Actions");
    qaTitle->setObjectName("sectionTitle");
    qaLayout->addWidget(qaTitle);
    qaLayout->addWidget(makeButton("Manage Cases", "", this, [this] { navigateTo(PageCases); }));
    qaLayout->addWidget(makeButton("Open Metadata Analyzer", "", this, [this] { navigateTo(PageMetadata); }));
    qaLayout->addWidget(makeButton("Verify / Compare Hashes", "", this, [this] { navigateTo(PageHash); }));
    qaLayout->addWidget(makeButton("Inspect in Hex Viewer", "", this, [this] { navigateTo(PageHex); }));
    qaLayout->addWidget(makeButton("Generate Report", "", this, [this] { navigateTo(PageReports); }));
    qaLayout->addStretch();
    midRow->addWidget(qaCard, 1);
    page->addLayout(midRow);

    // Bottom Row: Recent Cases + Recent Activity
    auto *botRow = new QHBoxLayout;
    botRow->setSpacing(14);

    auto *rcCol = new QVBoxLayout;
    auto *rcTitle = new QLabel("Recent Cases");
    rcTitle->setObjectName("sectionTitle");
    rcCol->addWidget(rcTitle);
    m_recentCasesView = makeTable(m_caseModel);
    rcCol->addWidget(m_recentCasesView);
    botRow->addLayout(rcCol, 1);

    auto *raCol = new QVBoxLayout;
    auto *raTitle = new QLabel("Recent Investigation Activity");
    raTitle->setObjectName("sectionTitle");
    raCol->addWidget(raTitle);
    m_recentActivityView = makeTable(m_activityModel);
    raCol->addWidget(m_recentActivityView);
    botRow->addLayout(raCol, 1);

    page->addLayout(botRow, 1);

    connect(m_recentCasesView, &QTableView::doubleClicked, this, [this](const QModelIndex &idx) {
        const int id = m_caseModel->index(idx.row(), 0).data().toInt();
        reloadCaseSelector(id);
        navigateTo(PageCases);
    });
}

void MainWindow::buildCasesPage(QVBoxLayout *page)
{
    auto *top = new QHBoxLayout;
    top->addWidget(makeButton("+ New Case", "primary", this, [this] { newCase(); }));
    top->addWidget(makeButton("Edit Active Case", "", this, [this] { editCase(); }));
    top->addWidget(makeButton("Close / Reopen", "", this, [this] { toggleCase(); }));
    top->addWidget(makeButton("Delete Case", "danger", this, [this] { deleteCase(); }));
    top->addStretch();
    page->addLayout(top);

    m_casesView = makeTable(m_caseModel);
    addSearchBar(page, m_casesView, "Search cases by ID, title, or investigator...", {"open", "closed"}, 5);
    page->addWidget(m_casesView, 1);

    auto *detailCard = makeCard();
    auto *dl = new QVBoxLayout(detailCard);
    dl->setContentsMargins(18, 14, 18, 14);
    dl->setSpacing(6);
    auto *hdr = new QHBoxLayout;
    auto *dt = new QLabel("Active Case Details");
    dt->setObjectName("sectionTitle");
    m_caseStatusBadge = new QLabel("NONE");
    m_caseStatusBadge->setObjectName("badgeInfo");
    hdr->addWidget(dt);
    hdr->addWidget(m_caseStatusBadge);
    hdr->addStretch();
    dl->addLayout(hdr);

    m_caseInfo = new QLabel("No case selected. Click '+ New Case' to start an investigation.");
    m_caseInfo->setWordWrap(true);
    m_caseInfo->setStyleSheet("color: #CBD5E1; line-height: 1.5;");
    dl->addWidget(m_caseInfo);
    page->addWidget(detailCard);

    connect(m_casesView, &QTableView::clicked, this, [this](const QModelIndex &idx) {
        const int id = m_caseModel->index(idx.row(), 0).data().toInt();
        if (id > 0 && id != caseId()) reloadCaseSelector(id);
    });
}

void MainWindow::buildEvidencePage(QVBoxLayout *page)
{
    auto *actions = new QHBoxLayout;
    actions->addWidget(makeButton("Import File", "primary", this, [this] { importFile(); }));
    actions->addWidget(makeButton("Import Folder", "teal", this, [this] { importFolder(); }));
    actions->addWidget(makeButton("Verify Hash", "", this, [this] { verify(); }));
    actions->addWidget(makeButton("Analyze Selected", "", this, [this] { inspect(); }));
    actions->addWidget(makeButton("Open in Hex", "", this, [this] {
        if (!selected(1).isEmpty()) { m_externalHexPath.clear(); showHex(0); navigateTo(PageHex); }
    }));
    actions->addStretch();
    page->addLayout(actions);

    m_evidence = makeTable(m_evidenceModel);
    addSearchBar(page, m_evidence, "Search evidence by filename, type, source, or SHA-256...",
                 {"MATCH", "MISMATCH", "UNREADABLE", "Not verified"}, 6);
    page->addWidget(m_evidence, 1);

    // Selected Evidence Detail Panel
    auto *detailCard = makeCard();
    auto *dl = new QVBoxLayout(detailCard);
    dl->setContentsMargins(18, 12, 18, 12);
    dl->setSpacing(6);
    auto *hdr = new QHBoxLayout;
    m_evDetailName = new QLabel("Select an evidence item to view details");
    m_evDetailName->setObjectName("sectionTitle");
    m_evDetailBadge = new QLabel("NO SELECTION");
    m_evDetailBadge->setObjectName("badgeInfo");
    hdr->addWidget(m_evDetailName);
    hdr->addWidget(m_evDetailBadge);
    hdr->addStretch();
    dl->addLayout(hdr);

    m_evDetailInfo = new QLabel("Original files are never modified. ForenSight operates on read-only working copies.");
    m_evDetailInfo->setObjectName("muted");
    m_evDetailInfo->setWordWrap(true);
    m_evDetailInfo->setTextInteractionFlags(Qt::TextSelectableByMouse);
    dl->addWidget(m_evDetailInfo);
    page->addWidget(detailCard);
}

void MainWindow::buildMetadataPage(QVBoxLayout *page)
{
    auto *hdrCard = makeCard();
    auto *hl = new QHBoxLayout(hdrCard);
    hl->setContentsMargins(18, 14, 18, 14);
    auto *left = new QVBoxLayout;
    m_metaFileTitle = new QLabel("No file analyzed yet");
    m_metaFileTitle->setObjectName("sectionTitle");
    auto *hint = new QLabel("Select an evidence item on Evidence Manager and click Analyze Selected, or pick a file below.");
    hint->setObjectName("muted");
    left->addWidget(m_metaFileTitle);
    left->addWidget(hint);
    hl->addLayout(left, 1);
    m_metaStatusBadge = new QLabel("IDLE");
    m_metaStatusBadge->setObjectName("badgeInfo");
    hl->addWidget(m_metaStatusBadge);
    hl->addWidget(makeButton("Analyze Selected Evidence", "primary", this, [this] { inspect(); }));
    page->addWidget(hdrCard);

    auto *tabs = new QTabWidget;

    auto *genTab = new QWidget;
    auto *gl = new QVBoxLayout(genTab);
    gl->setContentsMargins(12, 12, 12, 12);
    m_metaGeneral = makeKeyValueTable("Property", "Value");
    gl->addWidget(m_metaGeneral);
    tabs->addTab(genTab, "General & Signature");

    auto *tsTab = new QWidget;
    auto *tl = new QVBoxLayout(tsTab);
    tl->setContentsMargins(12, 12, 12, 12);
    auto *tsNote = new QLabel("Filesystem timestamps may change when copied or transferred; embedded EXIF timestamps originate inside the file itself.");
    tsNote->setObjectName("muted");
    tsNote->setWordWrap(true);
    tl->addWidget(tsNote);
    m_metaTimestamps = makeKeyValueTable("Timestamp Source", "Value");
    tl->addWidget(m_metaTimestamps);
    tabs->addTab(tsTab, "Timestamps");

    auto *exifTab = new QWidget;
    auto *el = new QVBoxLayout(exifTab);
    el->setContentsMargins(12, 12, 12, 12);
    m_metaExif = makeKeyValueTable("EXIF Tag", "Value");
    el->addWidget(m_metaExif);
    tabs->addTab(exifTab, "EXIF Metadata");

    auto *anomTab = new QWidget;
    auto *al = new QVBoxLayout(anomTab);
    al->setContentsMargins(12, 12, 12, 12);
    m_metaAnomalies = new QPlainTextEdit;
    m_metaAnomalies->setObjectName("monoView");
    m_metaAnomalies->setReadOnly(true);
    m_metaAnomalies->setPlaceholderText("No anomalies reported yet.");
    al->addWidget(m_metaAnomalies);
    tabs->addTab(anomTab, "Anomalies & Warnings");

    auto *rawTab = new QWidget;
    auto *rl = new QVBoxLayout(rawTab);
    rl->setContentsMargins(12, 12, 12, 12);
    m_details = new QPlainTextEdit;
    m_details->setObjectName("monoView");
    m_details->setReadOnly(true);
    m_details->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_details->setPlaceholderText("Full metadata and first 4 KB hex preview will appear here.");
    rl->addWidget(m_details);
    tabs->addTab(rawTab, "Raw Report & Header");

    page->addWidget(tabs, 1);
}

void MainWindow::buildTimelinePage(QVBoxLayout *page)
{
    auto *info = new QLabel("Chronological log of application-recorded investigation events for the active case. "
                            "These timestamps record when actions occurred in ForenSight and are distinct from extracted file timestamps.");
    info->setObjectName("muted");
    info->setWordWrap(true);
    page->addWidget(info);

    m_timeline = makeTable(m_timelineModel);
    addSearchBar(page, m_timeline, "Search timeline events...", {"case", "evidence", "verify", "metadata", "report"}, 1);
    page->addWidget(m_timeline, 1);
}

void MainWindow::buildHashPage(QVBoxLayout *page)
{
    auto *topRow = new QHBoxLayout;
    topRow->setSpacing(14);

    // Standalone SHA-256 generator
    auto *genCard = makeCard();
    auto *gl = new QVBoxLayout(genCard);
    gl->setContentsMargins(18, 14, 18, 14);
    gl->setSpacing(10);
    auto *gt = new QLabel("Generate SHA-256 Hash");
    gt->setObjectName("sectionTitle");
    gl->addWidget(gt);

    auto *pickRow = new QHBoxLayout;
    m_hashPathEdit = new QLineEdit;
    m_hashPathEdit->setPlaceholderText("Select any file to calculate SHA-256...");
    pickRow->addWidget(m_hashPathEdit, 1);
    pickRow->addWidget(makeButton("Browse...", "", this, [this] {
        const QString p = QFileDialog::getOpenFileName(this, "Select file to hash");
        if (!p.isEmpty()) m_hashPathEdit->setText(p);
    }));
    pickRow->addWidget(makeButton("Calculate", "primary", this, [this] { hashStandaloneFile(); }));
    gl->addLayout(pickRow);

    m_hashOutput = new QLineEdit;
    m_hashOutput->setReadOnly(true);
    m_hashOutput->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_hashOutput->setPlaceholderText("SHA-256 digest will appear here...");
    gl->addWidget(m_hashOutput);

    m_hashResultLabel = new QLabel("Note: A hash checks byte-level integrity, not legal authenticity.");
    m_hashResultLabel->setObjectName("muted");
    gl->addWidget(m_hashResultLabel);
    topRow->addWidget(genCard, 1);

    // File-to-file compare card
    auto *cmpCard = makeCard();
    auto *cl = new QVBoxLayout(cmpCard);
    cl->setContentsMargins(18, 14, 18, 14);
    cl->setSpacing(10);
    auto *ct = new QLabel("Compare Two Files");
    ct->setObjectName("sectionTitle");
    cl->addWidget(ct);

    auto *rowA = new QHBoxLayout;
    m_compareA = new QLineEdit;
    m_compareA->setPlaceholderText("First file path...");
    rowA->addWidget(m_compareA, 1);
    rowA->addWidget(makeButton("File A", "", this, [this] {
        const QString p = QFileDialog::getOpenFileName(this, "First file");
        if (!p.isEmpty()) m_compareA->setText(p);
    }));
    cl->addLayout(rowA);

    auto *rowB = new QHBoxLayout;
    m_compareB = new QLineEdit;
    m_compareB->setPlaceholderText("Second file path...");
    rowB->addWidget(m_compareB, 1);
    rowB->addWidget(makeButton("File B", "", this, [this] {
        const QString p = QFileDialog::getOpenFileName(this, "Second file");
        if (!p.isEmpty()) m_compareB->setText(p);
    }));
    cl->addLayout(rowB);

    auto *cmpAct = new QHBoxLayout;
    cmpAct->addWidget(makeButton("Compare Files", "teal", this, [this] { compareFiles(); }));
    cmpAct->addWidget(makeButton("Export Case Manifest", "", this, [this] { exportManifest(); }));
    m_compareResult = new QLabel("");
    cmpAct->addWidget(m_compareResult, 1);
    cl->addLayout(cmpAct);
    topRow->addWidget(cmpCard, 1);

    page->addLayout(topRow);

    auto *histHdr = new QLabel("Evidence Verification History");
    histHdr->setObjectName("sectionTitle");
    page->addWidget(histHdr);
    m_historyView = makeTable(m_historyModel);
    addSearchBar(page, m_historyView, "Search verification history...", {"MATCH", "MISMATCH", "UNREADABLE"}, 2);
    page->addWidget(m_historyView, 1);
}

void MainWindow::buildHexPage(QVBoxLayout *page)
{
    auto *infoCard = makeCard();
    auto *il = new QHBoxLayout(infoCard);
    il->setContentsMargins(16, 10, 16, 10);
    m_hexFileInfo = new QLabel("No file loaded. Select evidence or open any file in read-only mode.");
    m_hexFileInfo->setObjectName("muted");
    il->addWidget(m_hexFileInfo, 1);
    m_hexOffsetLabel = new QLabel("Offset: 0x00000000");
    m_hexOffsetLabel->setObjectName("badgeInfo");
    il->addWidget(m_hexOffsetLabel);
    il->addWidget(makeButton("Open File (Read-Only)", "primary", this, [this] { openHexFile(); }));
    page->addWidget(infoCard);

    auto *bar = new QHBoxLayout;
    auto *term = new QLineEdit;
    term->setPlaceholderText("Search ASCII text or hex bytes (e.g. 89 50 4E 47)...");
    auto *asHex = new QCheckBox("Hex bytes");
    auto *findBtn = makeButton("Find Next", "teal");
    m_hexJumpEdit = new QLineEdit;
    m_hexJumpEdit->setPlaceholderText("Offset (hex)");
    m_hexJumpEdit->setFixedWidth(120);
    auto *jumpBtn = makeButton("Go");
    auto *prevBtn = makeButton("◀ Prev 4 KB");
    auto *nextBtn = makeButton("Next 4 KB ▶");

    bar->addWidget(term, 1);
    bar->addWidget(asHex);
    bar->addWidget(findBtn);
    bar->addSpacing(8);
    bar->addWidget(m_hexJumpEdit);
    bar->addWidget(jumpBtn);
    bar->addSpacing(8);
    bar->addWidget(prevBtn);
    bar->addWidget(nextBtn);
    page->addLayout(bar);

    m_hex = new QPlainTextEdit;
    m_hex->setObjectName("monoView");
    m_hex->setReadOnly(true);
    m_hex->setLineWrapMode(QPlainTextEdit::NoWrap);
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    mono.setPointSize(10);
    m_hex->setFont(mono);
    page->addWidget(m_hex, 1);

    connect(findBtn, &QPushButton::clicked, this, [this, term, asHex] { searchHex(term->text(), asHex->isChecked()); });
    connect(term, &QLineEdit::returnPressed, this, [this, term, asHex] { searchHex(term->text(), asHex->isChecked()); });
    connect(prevBtn, &QPushButton::clicked, this, [this] { showHex(m_offset - 4096); });
    connect(nextBtn, &QPushButton::clicked, this, [this] { showHex(m_offset + 4096); });
    connect(jumpBtn, &QPushButton::clicked, this, [this] {
        bool ok = false;
        const qint64 off = m_hexJumpEdit->text().trimmed().toLongLong(&ok, 16);
        if (ok && off >= 0) showHex(off);
        else QMessageBox::information(this, "Jump to Offset", "Enter a valid hexadecimal offset (e.g., 100 or 1A00).");
    });
}

void MainWindow::buildReportsPage(QVBoxLayout *page)
{
    auto *card = makeCard();
    auto *cl = new QVBoxLayout(card);
    cl->setContentsMargins(20, 18, 20, 18);
    cl->setSpacing(12);

    auto *t = new QLabel("Generate Investigation Report");
    t->setObjectName("sectionTitle");
    cl->addWidget(t);

    m_reportCaseSummary = new QLabel("Select an active case from the top bar to export its report.");
    m_reportCaseSummary->setWordWrap(true);
    m_reportCaseSummary->setStyleSheet("color: #CBD5E1;");
    cl->addWidget(m_reportCaseSummary);

    auto *btns = new QHBoxLayout;
    btns->addWidget(makeButton("Export CSV Report", "primary", this, [this] { exportReport(); }));
    btns->addWidget(makeButton("Export PDF Report", "teal", this, [this] { exportPdf(); }));
    btns->addWidget(makeButton("Export SHA-256 Manifest", "", this, [this] { exportManifest(); }));
    btns->addStretch();
    cl->addLayout(btns);
    page->addWidget(card);

    auto *hLbl = new QLabel("Generated Report History");
    hLbl->setObjectName("sectionTitle");
    page->addWidget(hLbl);
    m_reportHistoryView = makeTable(m_reportHistoryModel);
    page->addWidget(m_reportHistoryView, 1);
}

void MainWindow::buildSettingsPage(QVBoxLayout *page)
{
    auto *card = makeCard();
    auto *cl = new QFormLayout(card);
    cl->setContentsMargins(20, 18, 20, 18);
    cl->setSpacing(12);

    auto *nameEdit = new QLineEdit(QSettings("ForenSight", "ForenSight").value("investigator").toString());
    nameEdit->setPlaceholderText("Default investigator name for new cases");
    connect(nameEdit, &QLineEdit::editingFinished, this, [nameEdit] {
        QSettings("ForenSight", "ForenSight").setValue("investigator", nameEdit->text().trimmed());
    });
    cl->addRow("Default Investigator", nameEdit);

    auto *wsLbl = new QLabel(m_workspace);
    wsLbl->setTextInteractionFlags(Qt::TextSelectableByMouse);
    wsLbl->setObjectName("muted");
    cl->addRow("Working Copies Directory", wsLbl);

    auto *verLbl = new QLabel("ForenSight 2.1  •  C++17 / Qt 6 / SQLite");
    verLbl->setObjectName("muted");
    cl->addRow("Application Version", verLbl);
    page->addWidget(card);

    auto *about = makeCard();
    auto *al = new QVBoxLayout(about);
    al->setContentsMargins(20, 16, 20, 16);
    auto *at = new QLabel("Forensic Handling Notice");
    at->setObjectName("sectionTitle");
    auto *ab = new QLabel("ForenSight is an educational and portfolio digital forensics toolkit. "
                          "It never modifies original evidence files and inspects controlled read-only working copies. "
                          "It does not perform physical disk imaging or deleted-file recovery, and a SHA-256 hash alone "
                          "does not establish authenticity or legal chain of custody.");
    ab->setObjectName("muted");
    ab->setWordWrap(true);
    al->addWidget(at);
    al->addWidget(ab);
    page->addWidget(about);

    page->addStretch();
}
