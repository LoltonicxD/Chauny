#pragma once
#include <QColor>
#include <QString>

namespace Theme {
inline const QColor primary("#141414");
inline const QColor secondary("#242424");
inline const QColor tertiary("#2f2f2f");
inline const QColor accent("#e67e22");
inline const QColor textMain("#ecf0f1");
inline const QColor textMuted("#95a5a6");
inline const QColor success("#27ae60");
inline const QColor error("#c0392b");
inline const QColor info("#2980b9");

inline QColor typeColor(const QString& type)
{
    const QString t = type.toLower();
    if (t == "maintenance") return QColor("#c0392b");
    if (t == "location") return QColor("#2980b9");
    if (t == "residence") return QColor("#27ae60");
    if (t == "scolaire") return QColor("#d4ac0d");
    return QColor("#e67e22"); // spectacle
}

inline QColor typeTextColor(const QString& type)
{
    return type.toLower() == "scolaire" ? QColor("#111111") : QColor("#ffffff");
}

inline QString typeLabel(const QString& type)
{
    const QString t = type.toLower();
    if (t == "scolaire") return "Scolaire";
    if (t == "residence") return "Résidence";
    if (t == "location") return "Location";
    if (t == "maintenance") return "Maintenance / Technique";
    return "Spectacle";
}

inline QString styleSheet()
{
    return R"(
QWidget { background-color: #141414; color: #ecf0f1; font-size: 10pt; }
QDialog { background-color: #242424; }
QLabel { background: transparent; }
QLineEdit, QComboBox, QSpinBox, QDateEdit {
    background-color: #2f2f2f; border: 1px solid #444; border-radius: 6px; padding: 6px; color: #ecf0f1;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDateEdit:focus { border: 1px solid #e67e22; }
QComboBox QAbstractItemView { background-color: #2f2f2f; selection-background-color: #e67e22; }
QPushButton {
    background-color: #2f2f2f; border: 1px solid #444; border-radius: 6px; padding: 7px 14px; color: #ecf0f1;
}
QPushButton:hover { border-color: #e67e22; }
QPushButton:checked { background-color: #e67e22; border-color: #e67e22; color: white; font-weight: bold; }
QPushButton:disabled { color: #666; }
QPushButton#primary { background-color: #e67e22; border: none; color: white; font-weight: bold; }
QPushButton#primary:hover { background-color: #d35400; }
QPushButton#danger { background-color: #c0392b; border: none; color: white; font-weight: bold; }
QPushButton#nav { background: transparent; border: none; padding: 8px 12px; color: #95a5a6; font-weight: bold; }
QPushButton#nav:checked { color: #e67e22; border-bottom: 2px solid #e67e22; border-radius: 0; background: transparent; }
QPushButton#nav:hover { color: #ecf0f1; }
QWidget#topbar { background-color: #1c1c1c; border-bottom: 1px solid #333; }
QFrame#card { background-color: #242424; border: 1px solid #333; border-radius: 12px; }
QFrame#card:hover { border-color: #e67e22; }
QFrame#month { background-color: #1c1c1c; border: 1px solid #2f2f2f; border-radius: 10px; }
QFrame#day { background-color: #242424; border: 1px solid #2f2f2f; border-radius: 6px; }
QFrame#dayToday { background-color: #242424; border: 2px solid #e67e22; border-radius: 6px; }
QFrame#dayDrop { background-color: #3a2a1a; border: 2px dashed #e67e22; border-radius: 6px; }
QScrollArea { border: none; }
QListWidget { background-color: #1c1c1c; border: 1px solid #333; border-radius: 8px; }
QTabWidget::pane { border: 1px solid #333; border-radius: 8px; }
QTabBar::tab { background: #2f2f2f; padding: 8px 18px; border-top-left-radius: 6px; border-top-right-radius: 6px; }
QTabBar::tab:selected { background: #e67e22; color: white; font-weight: bold; }
QCheckBox { background: transparent; spacing: 8px; }
QCheckBox::indicator { width: 16px; height: 16px; border: 1px solid #666; border-radius: 4px; background: #2f2f2f; }
QCheckBox::indicator:checked { background: #e67e22; border-color: #e67e22; }
QScrollBar:vertical { background: #1c1c1c; width: 12px; margin: 0; }
QScrollBar::handle:vertical { background: #444; border-radius: 5px; min-height: 30px; margin: 2px; }
QScrollBar::handle:vertical:hover { background: #e67e22; }
QScrollBar::add-line, QScrollBar::sub-line { height: 0; width: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }
QStatusBar { background-color: #1c1c1c; color: #ecf0f1; }
QToolTip { background-color: #2f2f2f; color: #ecf0f1; border: 1px solid #e67e22; }
)";
}
} // namespace Theme
