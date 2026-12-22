#pragma once
#include <QColor>
#include <QFrame>
#include <QLabel>
#include <QPainter>
#include <QString>
#include <QWidget>

namespace Theme {

inline constexpr const char *BgMain      = "#0B1120";
inline constexpr const char *BgSidebar   = "#111827";
inline constexpr const char *BgCard      = "#172235";
inline constexpr const char *BgSurface   = "#1E293B";
inline constexpr const char *Border      = "#263348";
inline constexpr const char *BorderSoft  = "#1E293B";
inline constexpr const char *Accent      = "#0EA5E9";
inline constexpr const char *AccentHover = "#38BDF8";
inline constexpr const char *Teal        = "#14B8A6";
inline constexpr const char *TextMain    = "#F8FAFC";
inline constexpr const char *TextMuted   = "#94A3B8";
inline constexpr const char *Success     = "#22C55E";
inline constexpr const char *Warning     = "#F59E0B";
inline constexpr const char *Danger      = "#EF4444";

inline QString stylesheet()
{
    return QStringLiteral(R"(
        * {
            font-size: 13px;
            color: #F8FAFC;
        }
        QMainWindow, QWidget#root {
            background: #0B1120;
        }
        QDialog {
            background: #0F172A;
        }
        QWidget#sidebar {
            background: #111827;
            border-right: 1px solid #1E293B;
        }
        QWidget#topbar {
            background: #0F172A;
            border-bottom: 1px solid #1E293B;
        }
        QWidget#pageHost {
            background: #0B1120;
        }
        QScrollArea {
            background: transparent;
            border: 0;
        }
        QScrollArea > QWidget > QWidget {
            background: transparent;
        }

        /* Sidebar typography & nav buttons */
        QLabel#brandTitle {
            font-size: 17px;
            font-weight: 800;
            letter-spacing: 1.5px;
            color: #F8FAFC;
        }
        QLabel#brandSub {
            font-size: 11px;
            color: #14B8A6;
            font-weight: 600;
        }
        QLabel#navSection {
            font-size: 10px;
            font-weight: 700;
            letter-spacing: 1.2px;
            color: #64748B;
            padding: 12px 14px 4px 14px;
        }
        QPushButton#navItem {
            background: transparent;
            color: #94A3B8;
            text-align: left;
            border: 0;
            border-left: 3px solid transparent;
            border-radius: 0px;
            padding: 9px 14px;
            font-size: 13px;
            font-weight: 500;
        }
        QPushButton#navItem:hover {
            background: #172235;
            color: #F8FAFC;
        }
        QPushButton#navItem:checked {
            background: #172235;
            color: #0EA5E9;
            border-left: 3px solid #0EA5E9;
            font-weight: 600;
        }

        /* Headings */
        QLabel#pageTitle {
            font-size: 20px;
            font-weight: 700;
            color: #F8FAFC;
        }
        QLabel#breadcrumb {
            font-size: 11px;
            color: #64748B;
        }
        QLabel#heroTitle {
            font-size: 22px;
            font-weight: 700;
            color: #F8FAFC;
        }
        QLabel#sectionTitle {
            font-size: 14px;
            font-weight: 700;
            color: #F8FAFC;
        }
        QLabel#muted {
            color: #94A3B8;
            font-size: 12px;
        }
        QLabel#kpiValue {
            font-size: 28px;
            font-weight: 700;
            color: #F8FAFC;
        }
        QLabel#kpiLabel {
            font-size: 12px;
            font-weight: 600;
            color: #94A3B8;
        }
        QLabel#kpiSub {
            font-size: 11px;
            color: #64748B;
        }
        QLabel#badgeInfo {
            background: #0C4A6E;
            color: #38BDF8;
            border: 1px solid #0369A1;
            border-radius: 10px;
            padding: 3px 10px;
            font-size: 11px;
            font-weight: 700;
        }
        QLabel#badgeSuccess {
            background: #052E16;
            color: #4ADE80;
            border: 1px solid #166534;
            border-radius: 10px;
            padding: 3px 10px;
            font-size: 11px;
            font-weight: 700;
        }
        QLabel#badgeWarn {
            background: #451A03;
            color: #FBBF24;
            border: 1px solid #92400E;
            border-radius: 10px;
            padding: 3px 10px;
            font-size: 11px;
            font-weight: 700;
        }
        QLabel#badgeDanger {
            background: #450A0A;
            color: #F87171;
            border: 1px solid #991B1B;
            border-radius: 10px;
            padding: 3px 10px;
            font-size: 11px;
            font-weight: 700;
        }

        /* Cards & panels */
        QFrame#card {
            background: #172235;
            border: 1px solid #263348;
            border-radius: 10px;
        }
        QFrame#surface {
            background: #1E293B;
            border: 1px solid #334155;
            border-radius: 8px;
        }
        QFrame#divider {
            background: #1E293B;
            max-height: 1px;
            min-height: 1px;
        }

        /* Buttons */
        QPushButton {
            background: #1E293B;
            color: #F8FAFC;
            border: 1px solid #334155;
            border-radius: 7px;
            padding: 7px 14px;
            font-weight: 600;
        }
        QPushButton:hover {
            background: #273449;
            border-color: #475569;
        }
        QPushButton:pressed {
            background: #172235;
        }
        QPushButton:disabled {
            color: #64748B;
            border-color: #1E293B;
            background: #111827;
        }
        QPushButton#primary {
            background: #0EA5E9;
            color: #0B1120;
            border: 0;
            font-weight: 700;
        }
        QPushButton#primary:hover {
            background: #38BDF8;
        }
        QPushButton#teal {
            background: #14B8A6;
            color: #0B1120;
            border: 0;
            font-weight: 700;
        }
        QPushButton#teal:hover {
            background: #2DD4BF;
        }
        QPushButton#danger {
            background: #7F1D1D;
            color: #FEE2E2;
            border: 1px solid #991B1B;
        }
        QPushButton#danger:hover {
            background: #DC2626;
            color: #FFFFFF;
        }
        QPushButton#ghost {
            background: transparent;
            color: #94A3B8;
            border: 1px solid transparent;
            padding: 6px 10px;
        }
        QPushButton#ghost:hover {
            background: #1E293B;
            color: #F8FAFC;
            border-color: #334155;
        }

        /* Inputs */
        QLineEdit, QTextEdit, QPlainTextEdit, QComboBox, QSpinBox {
            background: #1E293B;
            color: #F8FAFC;
            border: 1px solid #334155;
            border-radius: 7px;
            padding: 7px 10px;
            selection-background-color: #0284C7;
        }
        QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QComboBox:focus {
            border: 1px solid #0EA5E9;
        }
        QPlainTextEdit#monoView {
            background: #0F172A;
            border: 1px solid #263348;
            border-radius: 8px;
            padding: 10px;
            color: #E2E8F0;
        }
        QComboBox::drop-down {
            border: 0;
            width: 24px;
        }
        QComboBox QAbstractItemView {
            background: #1E293B;
            border: 1px solid #334155;
            selection-background-color: #0284C7;
            color: #F8FAFC;
            outline: 0;
        }
        QCheckBox {
            spacing: 7px;
            color: #CBD5E1;
        }
        QCheckBox::indicator {
            width: 16px;
            height: 16px;
            border-radius: 4px;
            border: 1px solid #475569;
            background: #1E293B;
        }
        QCheckBox::indicator:checked {
            background: #0EA5E9;
            border-color: #0EA5E9;
        }

        /* Tables */
        QTableView, QTableWidget {
            background: #172235;
            alternate-background-color: #1A273D;
            border: 1px solid #263348;
            border-radius: 8px;
            gridline-color: #1E293B;
            selection-background-color: #0C4A6E;
            selection-color: #F8FAFC;
            outline: 0;
        }
        QTableView::item, QTableWidget::item {
            padding: 6px 10px;
            border-bottom: 1px solid #1E293B;
        }
        QTableView::item:hover, QTableWidget::item:hover {
            background: #1E2D45;
        }
        QHeaderView::section {
            background: #111827;
            color: #94A3B8;
            border: 0;
            border-bottom: 1px solid #263348;
            padding: 9px 10px;
            font-size: 11px;
            font-weight: 700;
            text-transform: uppercase;
            letter-spacing: 0.5px;
        }

        /* Progress Bars */
        QProgressBar {
            background: #0F172A;
            border: 1px solid #263348;
            border-radius: 6px;
            height: 20px;
            text-align: center;
            font-size: 11px;
            font-weight: 600;
            color: #E2E8F0;
        }
        QProgressBar::chunk {
            background: #0EA5E9;
            border-radius: 5px;
        }
        QProgressBar#barMatch::chunk { background: #22C55E; }
        QProgressBar#barMismatch::chunk { background: #EF4444; }
        QProgressBar#barUnreadable::chunk { background: #F59E0B; }
        QProgressBar#barPending::chunk { background: #0EA5E9; }

        /* Tabs */
        QTabWidget::pane {
            border: 1px solid #263348;
            border-radius: 8px;
            background: #172235;
        }
        QTabBar::tab {
            background: #111827;
            color: #94A3B8;
            padding: 8px 16px;
            border: 1px solid #1E293B;
            border-bottom: 0;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
            margin-right: 2px;
            font-weight: 600;
        }
        QTabBar::tab:selected {
            background: #172235;
            color: #0EA5E9;
            border-color: #263348;
        }

        /* Scrollbars */
        QScrollBar:vertical {
            background: #0B1120;
            width: 10px;
            margin: 0;
        }
        QScrollBar::handle:vertical {
            background: #334155;
            border-radius: 5px;
            min-height: 24px;
        }
        QScrollBar::handle:vertical:hover {
            background: #475569;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0;
        }
        QScrollBar:horizontal {
            background: #0B1120;
            height: 10px;
        }
        QScrollBar::handle:horizontal {
            background: #334155;
            border-radius: 5px;
            min-width: 24px;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0;
        }

        /* Splitter & Statusbar & Tooltips */
        QSplitter::handle {
            background: #1E293B;
        }
        QStatusBar {
            background: #0F172A;
            border-top: 1px solid #1E293B;
            color: #94A3B8;
            font-size: 12px;
        }
        QToolTip {
            background: #1E293B;
            color: #F8FAFC;
            border: 1px solid #334155;
            padding: 4px 8px;
        }
    )");
}

// Crisp donut chart widget for dashboard evidence integrity breakdown
class IntegrityDonut : public QWidget {
public:
    explicit IntegrityDonut(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumSize(160, 160);
        setMaximumSize(185, 185);
    }
    void setCounts(int match, int mismatch, int unreadable, int pending) {
        m_match = match;
        m_mismatch = mismatch;
        m_unreadable = unreadable;
        m_pending = pending;
        update();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const int side = qMin(width(), height()) - 20;
        const QRectF rect((width() - side) / 2.0, (height() - side) / 2.0, side, side);
        const int penW = 18;
        const int total = m_match + m_mismatch + m_unreadable + m_pending;

        // Track ring
        p.setPen(QPen(QColor("#1E293B"), penW, Qt::SolidLine, Qt::FlatCap));
        p.drawEllipse(rect);

        if (total > 0) {
            struct Slice { int val; QColor col; };
            const Slice slices[] = {
                {m_match,      QColor(Success)},
                {m_mismatch,   QColor(Danger)},
                {m_unreadable, QColor(Warning)},
                {m_pending,    QColor(Accent)},
            };
            double startDeg = 90.0;
            for (const Slice &s : slices) {
                if (s.val <= 0) continue;
                const double span = -(double(s.val) / total) * 360.0;
                p.setPen(QPen(s.col, penW, Qt::SolidLine, Qt::FlatCap));
                p.drawArc(rect, int(startDeg * 16), int(span * 16));
                startDeg += span;
            }
        }

        p.setPen(QColor(TextMain));
        QFont f = p.font();
        f.setPointSize(20);
        f.setBold(true);
        p.setFont(f);
        p.drawText(rect.adjusted(0, -10, 0, -10), Qt::AlignCenter, QString::number(total));

        p.setPen(QColor(TextMuted));
        f.setPointSize(9);
        f.setBold(false);
        p.setFont(f);
        p.drawText(rect.adjusted(0, 18, 0, 18), Qt::AlignCenter, total == 1 ? "ITEM" : "ITEMS");
    }
private:
    int m_match = 0, m_mismatch = 0, m_unreadable = 0, m_pending = 0;
};

} // namespace Theme
