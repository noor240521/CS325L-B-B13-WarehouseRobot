#ifndef B13_THEME_H
#define B13_THEME_H

#include <QString>

namespace Theme {

// Industrial Dark Robotics Palette
inline const char *BG_CANVAS      = "#080E1A";
inline const char *BG_SIDEBAR     = "#0C1424";
inline const char *BG_TOPBAR      = "#0D1526";
inline const char *BG_CARD        = "#121D31";
inline const char *BG_ELEVATED    = "#18263F";
inline const char *BG_INPUT       = "#0F192B";
inline const char *BORDER         = "#22334D";
inline const char *BORDER_STRONG  = "#31496B";

inline const char *TEXT_PRIMARY   = "#F1F5F9";
inline const char *TEXT_SECONDARY = "#94A3B8";
inline const char *TEXT_MUTED     = "#64748B";

inline const char *CYAN           = "#0EA5E9";
inline const char *CYAN_LIGHT     = "#38BDF8";
inline const char *EMERALD        = "#10B981";
inline const char *EMERALD_LIGHT  = "#34D399";
inline const char *AMBER          = "#F59E0B";
inline const char *AMBER_LIGHT    = "#FBBF24";
inline const char *CRIMSON        = "#EF4444";
inline const char *CRIMSON_LIGHT  = "#F87171";
inline const char *VIOLET         = "#8B5CF6";

inline QString globalStyleSheet() {
    return QStringLiteral(R"(
        QMainWindow, QDialog {
            background-color: #080E1A;
            color: #F1F5F9;
        }
        QWidget {
            color: #F1F5F9;
            font-family: 'Ubuntu', 'Inter', 'DejaVu Sans', 'Segoe UI', sans-serif;
            font-size: 13px;
        }
        QWidget#pageRoot {
            background-color: #080E1A;
        }
        QFrame#sidebar {
            background-color: #0C1424;
            border-right: 1px solid #1E2E46;
        }
        QFrame#topbar {
            background-color: #0D1526;
            border-bottom: 1px solid #1E2E46;
        }
        QFrame#card {
            background-color: #121D31;
            border: 1px solid #22334D;
            border-radius: 12px;
        }
        QFrame#subcard {
            background-color: #162338;
            border: 1px solid #243651;
            border-radius: 10px;
        }
        QFrame#divider {
            background-color: #22334D;
            border: none;
        }
        QLabel {
            background: transparent;
            border: none;
        }
        QPushButton#navBtn {
            background-color: transparent;
            color: #94A3B8;
            border: 1px solid transparent;
            border-radius: 8px;
            padding: 10px 14px;
            text-align: left;
            font-size: 13px;
            font-weight: 500;
        }
        QPushButton#navBtn:hover {
            background-color: #152238;
            color: #E2E8F0;
        }
        QPushButton#navBtn[active="true"] {
            background-color: #172B49;
            color: #38BDF8;
            border: 1px solid #1E4976;
            font-weight: 700;
        }
        QPushButton {
            background-color: #1E2F4A;
            color: #E2E8F0;
            border: 1px solid #2E4466;
            border-radius: 8px;
            padding: 8px 16px;
            font-weight: 600;
        }
        QPushButton:hover {
            background-color: #263B5C;
            border-color: #3E5A85;
        }
        QPushButton:pressed {
            background-color: #16243A;
        }
        QPushButton:disabled {
            background-color: #111A2B;
            color: #475569;
            border-color: #1A273D;
        }
        QPushButton#btnPrimary {
            background-color: #0284C7;
            color: #FFFFFF;
            border: 1px solid #0EA5E9;
        }
        QPushButton#btnPrimary:hover {
            background-color: #0EA5E9;
        }
        QPushButton#btnPrimary:disabled {
            background-color: #111A2B;
            color: #475569;
            border-color: #1A273D;
        }
        QPushButton#btnSuccess {
            background-color: #059669;
            color: #FFFFFF;
            border: 1px solid #10B981;
        }
        QPushButton#btnSuccess:hover {
            background-color: #10B981;
        }
        QPushButton#btnSuccess:disabled {
            background-color: #111A2B;
            color: #475569;
            border-color: #1A273D;
        }
        QPushButton#btnWarning {
            background-color: #B45309;
            color: #FFFFFF;
            border: 1px solid #D97706;
        }
        QPushButton#btnWarning:hover {
            background-color: #D97706;
        }
        QPushButton#btnWarning:disabled {
            background-color: #111A2B;
            color: #475569;
            border-color: #1A273D;
        }
        QPushButton#btnDanger {
            background-color: #DC2626;
            color: #FFFFFF;
            border: 1px solid #EF4444;
        }
        QPushButton#btnDanger:hover {
            background-color: #EF4444;
        }
        QPushButton#btnDanger:disabled {
            background-color: #111A2B;
            color: #475569;
            border-color: #1A273D;
        }
        QTableWidget {
            background-color: #101A2C;
            alternate-background-color: #142138;
            border: 1px solid #22334D;
            border-radius: 10px;
            gridline-color: #1B2A42;
            selection-background-color: #1D3557;
            selection-color: #F8FAFC;
            outline: none;
        }
        QTableWidget::item {
            padding: 6px 10px;
            border: none;
        }
        QHeaderView::section {
            background-color: #0D1626;
            color: #94A3B8;
            padding: 9px 10px;
            border: none;
            border-bottom: 1px solid #22334D;
            font-size: 11px;
            font-weight: 700;
            letter-spacing: 0.6px;
            text-transform: uppercase;
        }
        QTableCornerButton::section {
            background-color: #0D1626;
            border: none;
        }
        QProgressBar {
            background-color: #0B1322;
            border: 1px solid #22334D;
            border-radius: 7px;
            text-align: center;
            color: #F8FAFC;
            font-size: 11px;
            font-weight: 600;
        }
        QProgressBar::chunk {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                              stop:0 #0284C7, stop:1 #38BDF8);
            border-radius: 6px;
        }
        QLineEdit, QSpinBox, QComboBox {
            background-color: #0F192B;
            color: #F1F5F9;
            border: 1px solid #273A57;
            border-radius: 8px;
            padding: 7px 11px;
            selection-background-color: #0284C7;
        }
        QLineEdit:focus, QSpinBox:focus, QComboBox:focus {
            border-color: #0EA5E9;
        }
        QComboBox::drop-down {
            border: none;
            width: 24px;
        }
        QComboBox QAbstractItemView {
            background-color: #121D31;
            color: #F1F5F9;
            border: 1px solid #2E4466;
            selection-background-color: #1D3557;
        }
        QPlainTextEdit, QTextEdit {
            background-color: #0A111E;
            color: #CBD5E1;
            border: 1px solid #22334D;
            border-radius: 8px;
            padding: 8px;
            font-family: 'DejaVu Sans Mono', 'Ubuntu Mono', 'Consolas', monospace;
            font-size: 12px;
        }
        QScrollArea {
            background: transparent;
            border: none;
        }
        QScrollBar:vertical {
            background: #0C1424;
            width: 10px;
            margin: 0;
        }
        QScrollBar::handle:vertical {
            background: #273A57;
            min-height: 28px;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical:hover {
            background: #3B5478;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0;
        }
        QScrollBar:horizontal {
            background: #0C1424;
            height: 10px;
            margin: 0;
        }
        QScrollBar::handle:horizontal {
            background: #273A57;
            min-width: 28px;
            border-radius: 5px;
        }
        QScrollBar::handle:horizontal:hover {
            background: #3B5478;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0;
        }
        QMessageBox {
            background-color: #121D31;
        }
        QToolTip {
            background-color: #1E293B;
            color: #F1F5F9;
            border: 1px solid #334155;
            padding: 4px 8px;
            border-radius: 4px;
        }
    )");
}

} // namespace Theme

#endif // B13_THEME_H
