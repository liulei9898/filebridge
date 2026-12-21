namespace {
const char* const kLightStyleSheet = R"(
QMainWindow, QWidget#centralArea { background: #f6f8fa; }

/* ---------- 顶部工具栏 ---------- */
QToolBar#mainToolBar {
    background: #ffffff;
    border: none;
    border-bottom: 1px solid #e2e8f0;
    padding: 6px 12px;
    spacing: 3px;
}
QToolBar#mainToolBar QToolButton {
    color: #33475b;
    background: transparent;
    border: 1px solid transparent;
    border-radius: 8px;
    padding: 7px;
    min-width: 30px;
    margin: 0 1px;
}
QToolBar#mainToolBar QToolButton:hover {
    background: #f0f5ff;
    border-color: #dbe6fb;
    color: #1f4f9e;
}
QToolBar#mainToolBar QToolButton:pressed { background: #e2ecff; }
QToolBar#mainToolBar QToolButton:checked {
    background: #e8f0ff;
    border-color: #cfe0ff;
    color: #1f4f9e;
}
QToolBar#mainToolBar QToolButton:disabled { color: #b6c0cd; }
QToolBar#mainToolBar QToolButton#primaryAction {
    background: #2f6feb;
    border-color: #2f6feb;
    color: #ffffff;
    font-weight: 600;
    padding: 7px 14px;
    min-width: 0;
}
QToolBar#mainToolBar QToolButton#primaryAction:hover {
    background: #2a63d4;
    border-color: #2a63d4;
    color: #ffffff;
}
QToolBar#mainToolBar QToolButton#primaryAction:disabled {
    background: #cfdcf6;
    border-color: #cfdcf6;
    color: #ffffff;
}
QToolBar::separator { background: #e8eef6; width: 1px; margin: 6px 9px; }

QLabel#brandTitle { color: #16233a; font-size: 10pt; font-weight: 700; }
QLabel#brandSub { color: #8a96a8; font-size: 8pt; }

/* ---------- 左右面板 ---------- */
QWidget#panel {
    background: #ffffff;
    border: 1px solid #e2e8f0;
    border-radius: 10px;
}
QWidget#panel[dragActive="true"] {
    border: 1px dashed #2f6feb;
    background: #f8fbff;
}
QWidget#panelHeader {
    background: #ffffff;
    border-bottom: 1px solid #edf1f7;
    border-top-left-radius: 10px;
    border-top-right-radius: 10px;
}
QLabel#panelTitle { color: #16233a; font-weight: 600; }
QLabel#emptyTitle { color: #1f2b3a; font-size: 11pt; font-weight: 600; }
QLabel#emptyHint { color: #8a96a8; }
QPushButton#primaryButton {
    background: #2f6feb;
    border: 1px solid #2f6feb;
    border-radius: 8px;
    color: #ffffff;
    font-weight: 600;
    padding: 8px 20px;
}
QPushButton#primaryButton:hover { background: #2a63d4; border-color: #2a63d4; }
QPushButton#primaryButton:pressed { background: #2457bd; border-color: #2457bd; }
QLabel#remoteBadge {
    color: #8a96a8;
    background: #f2f5f9;
    border: 1px solid #e4eaf3;
    border-radius: 8px;
    padding: 1px 8px;
    font-size: 8pt;
}
QLabel#remoteBadge[online="true"] {
    color: #0f7b4f;
    background: #e9f8f0;
    border-color: #c9edda;
}

QToolButton#iconButton {
    border: 1px solid transparent;
    background: transparent;
    border-radius: 6px;
    padding: 3px;
}
QToolButton#iconButton:hover { background: #eef4ff; border-color: #dbe6fb; }
QToolButton#iconButton:pressed { background: #e2ecff; }
QToolButton#iconButton:disabled { background: transparent; border-color: transparent; }

/* ---------- 输入框 ---------- */
QLineEdit, QSpinBox {
    border: 1px solid #dce4ee;
    border-radius: 6px;
    padding: 5px 9px;
    background: #ffffff;
    color: #22323f;
    selection-background-color: #2f6feb;
    selection-color: #ffffff;
}
QLineEdit:hover, QSpinBox:hover { border-color: #c6d4e6; }
QLineEdit:focus, QSpinBox:focus { border-color: #2f6feb; }
QLineEdit:disabled { background: #f4f6f9; color: #9aa6b4; border-color: #e6ebf2; }

/* ---------- 文件列表 ---------- */
QTableView {
    border: none;
    background: #ffffff;
    alternate-background-color: #fafcff;
    selection-background-color: #e6efff;
    selection-color: #14243a;
    outline: none;
    color: #263445;
    gridline-color: transparent;
}
QTableView::item { padding: 2px 8px; border: none; }
QTableView::item:hover { background: #f4f8ff; }
QHeaderView { background: #f7f9fc; }
QHeaderView::section {
    background: #f7f9fc;
    color: #6b7c93;
    border: none;
    border-bottom: 1px solid #e8eef6;
    padding: 7px 8px;
    font-size: 8pt;
    font-weight: 600;
}
QHeaderView::section:hover { background: #eef4fd; color: #33475b; }
QTableCornerButton::section { background: #f7f9fc; border: none; }

QScrollBar:vertical { background: transparent; width: 11px; margin: 2px; }
QScrollBar::handle:vertical { background: #c6d2e0; border-radius: 4px; min-height: 28px; }
QScrollBar::handle:vertical:hover { background: #a9bacd; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QScrollBar:horizontal { background: transparent; height: 11px; margin: 2px; }
QScrollBar::handle:horizontal { background: #c6d2e0; border-radius: 4px; min-width: 28px; }
QScrollBar::handle:horizontal:hover { background: #a9bacd; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }

/* ---------- 传输条 ---------- */
QWidget#transferBar {
    background: #ffffff;
    border: 1px solid #e2e8f0;
    border-radius: 10px;
}
QLabel#transferLabel { color: #33475b; }
QProgressBar {
    border: 1px solid #dbe4ef;
    border-radius: 8px;
    background: #f1f5fa;
    color: #24344a;
    text-align: center;
    min-height: 16px;
    max-height: 16px;
    font-size: 8pt;
}
QProgressBar::chunk {
    border-radius: 7px;
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                stop:0 #5b9bff, stop:1 #2f6feb);
}
QToolButton#cancelButton {
    border: 1px solid #dce4ee;
    border-radius: 7px;
    padding: 5px 12px;
    background: #ffffff;
    color: #33475b;
}
QToolButton#cancelButton:hover { background: #f2f6fc; border-color: #c6d4e6; }
QToolButton#cancelButton:disabled { color: #a9b4c1; border-color: #e8eef6; }

/* ---------- 状态栏 / 日志 ---------- */
QStatusBar { background: #ffffff; border-top: 1px solid #e2e8f0; color: #5a6b7e; }
QStatusBar::item { border: none; }
QLabel#countLabel { color: #8a96a8; padding-right: 8px; }

QDockWidget { color: #33475b; }
QDockWidget::title {
    background: #f7f9fc;
    padding: 6px 10px;
    border: 1px solid #e2e8f0;
}
QPlainTextEdit#logView {
    background: #fbfcfe;
    color: #3d4d5e;
    border: none;
    font-family: "Consolas", "Microsoft YaHei UI";
    font-size: 8pt;
}

/* ---------- 对话框 ---------- */
QDialog { background: #ffffff; }
QLabel#dialogTitle { font-size: 11pt; font-weight: 600; color: #16233a; }
QLabel#dialogHint { color: #6b7c93; }
QCheckBox { color: #33475b; spacing: 6px; }
QPushButton {
    background: #ffffff;
    border: 1px solid #d3dce8;
    border-radius: 7px;
    padding: 6px 18px;
    color: #33475b;
}
QPushButton:hover { background: #f3f7fd; border-color: #c6d4e6; }
QPushButton:pressed { background: #e9f0fb; }
QPushButton:default {
    background: #2f6feb;
    border-color: #2f6feb;
    color: #ffffff;
    font-weight: 600;
}
QPushButton:default:hover { background: #2a63d4; border-color: #2a63d4; }
QPushButton:disabled { color: #a9b4c1; background: #f6f8fb; border-color: #e8eef6; }

/* ---------- 菜单 / 提示 ---------- */
QMenu {
    background: #ffffff;
    border: 1px solid #e0e7f0;
    border-radius: 8px;
    padding: 6px;
}
QMenu::item { padding: 7px 24px 7px 12px; border-radius: 5px; color: #33475b; }
QMenu::item:selected { background: #eaf2ff; color: #1f4f9e; }
QMenu::item:disabled { color: #b6c0cd; }
QMenu::separator { height: 1px; background: #eef2f7; margin: 5px 8px; }
QToolTip {
    background: #1f2d3d;
    color: #f5f8fc;
    border: none;
    padding: 5px 8px;
}

QSplitter::handle { background: transparent; }
QSplitter::handle:hover { background: #dbe6fb; }
)";
} // namespace

#include "theme.h"

#include <QApplication>
#include <QSettings>

namespace {
bool g_dark = false;
} // namespace

namespace Theme {

void init()
{
    const QStringList args = QCoreApplication::arguments();
    if (args.contains(QStringLiteral("--dark"))) {
        g_dark = true;
        return;
    }
    if (args.contains(QStringLiteral("--light"))) {
        g_dark = false;
        return;
    }
    QSettings settings(QStringLiteral("FileBridge"), QStringLiteral("FileBridge"));
    g_dark = settings.value(QStringLiteral("ui/theme")).toString() == QStringLiteral("dark");
}

bool isDark()
{
    return g_dark;
}

void setDark(bool dark)
{
    g_dark = dark;
    QSettings settings(QStringLiteral("FileBridge"), QStringLiteral("FileBridge"));
    settings.setValue(QStringLiteral("ui/theme"), dark ? QStringLiteral("dark") : QStringLiteral("light"));
}

QString styleSheet()
{
    return g_dark ? darkStyleSheet() : QString::fromUtf8(kLightStyleSheet);
}

QIcon icon(const QString& name)
{
    const QString path = g_dark ? QStringLiteral(":/icons/dark/%1.svg").arg(name)
                                : QStringLiteral(":/icons/%1.svg").arg(name);
    return QIcon(path);
}

QString darkStyleSheet()
{
    return QStringLiteral(R"(
QMainWindow, QWidget#centralArea { background: #0f151d; }

/* ---------- 顶部工具栏 ---------- */
QToolBar#mainToolBar {
    background: #141c26;
    border: none;
    border-bottom: 1px solid #22303f;
    padding: 6px 12px;
    spacing: 3px;
}
QToolBar#mainToolBar QToolButton {
    color: #c2cfe0;
    background: transparent;
    border: 1px solid transparent;
    border-radius: 8px;
    padding: 7px;
    min-width: 30px;
    margin: 0 1px;
}
QToolBar#mainToolBar QToolButton:hover {
    background: #1c2836;
    border-color: #2b3b4d;
}
QToolBar#mainToolBar QToolButton:pressed { background: #22303f; }
QToolBar#mainToolBar QToolButton:checked {
    background: #1d3050;
    border-color: #2c4877;
    color: #cfe0ff;
}
QToolBar#mainToolBar QToolButton:disabled { color: #55637a; }
QToolBar#mainToolBar QToolButton#primaryAction {
    background: #2f6feb;
    border-color: #2f6feb;
    color: #ffffff;
    font-weight: 600;
    padding: 7px 14px;
    min-width: 0;
}
QToolBar#mainToolBar QToolButton#primaryAction:hover {
    background: #4c8dff;
    border-color: #4c8dff;
    color: #ffffff;
}
QToolBar#mainToolBar QToolButton#primaryAction:disabled {
    background: #24344d;
    border-color: #24344d;
    color: #7f90a8;
}
QToolBar::separator { background: #22303f; width: 1px; margin: 6px 9px; }

QLabel#brandTitle { color: #e2ebf7; font-size: 10pt; font-weight: 700; }
QLabel#brandSub { color: #7f8fa4; font-size: 8pt; }

/* ---------- 左右面板 ---------- */
QWidget#panel {
    background: #161e29;
    border: 1px solid #22303f;
    border-radius: 12px;
}
QWidget#panel[dragActive="true"] {
    border: 1px dashed #4c8dff;
    background: #172231;
}
QWidget#panelHeader {
    background: #18212d;
    border-bottom: 1px solid #22303f;
    border-top-left-radius: 12px;
    border-top-right-radius: 12px;
}
QLabel#panelTitle { color: #dbe5f1; font-weight: 600; }
QLabel#emptyTitle { color: #dfe8f4; font-size: 11pt; font-weight: 600; }
QLabel#emptyHint { color: #7f8fa4; }
QPushButton#primaryButton {
    background: #2f6feb;
    border: 1px solid #2f6feb;
    border-radius: 8px;
    color: #ffffff;
    font-weight: 600;
    padding: 8px 20px;
}
QPushButton#primaryButton:hover { background: #4c8dff; border-color: #4c8dff; }
QPushButton#primaryButton:pressed { background: #2457bd; border-color: #2457bd; }

QLabel#remoteBadge {
    color: #8695a9;
    background: #1b2431;
    border: 1px solid #263445;
    border-radius: 8px;
    padding: 1px 8px;
    font-size: 8pt;
}
QLabel#remoteBadge[online="true"] {
    color: #58d29a;
    background: #142a22;
    border-color: #1e4436;
}

QToolButton#iconButton {
    border: 1px solid transparent;
    background: transparent;
    border-radius: 6px;
    padding: 3px;
}
QToolButton#iconButton:hover { background: #1c2836; border-color: #2b3b4d; }
QToolButton#iconButton:pressed { background: #22303f; }
QToolButton#iconButton:disabled { background: transparent; border-color: transparent; }

/* ---------- 输入框 ---------- */
QLineEdit, QSpinBox {
    border: 1px solid #263445;
    border-radius: 6px;
    padding: 5px 9px;
    background: #111925;
    color: #d7e2ef;
    selection-background-color: #2f6feb;
    selection-color: #ffffff;
}
QLineEdit:hover, QSpinBox:hover { border-color: #33465c; }
QLineEdit:focus, QSpinBox:focus { border-color: #4c8dff; }
QLineEdit:disabled { background: #131b26; color: #5d6b7e; border-color: #1f2b38; }

/* ---------- 文件列表 ---------- */
QTableView {
    border: none;
    background: #161e29;
    alternate-background-color: #18212d;
    selection-background-color: #1e3557;
    selection-color: #e8f0fb;
    outline: none;
    color: #cfdae8;
    gridline-color: transparent;
}
QTableView::item { padding: 2px 8px; border: none; }
QTableView::item:hover { background: #1a2331; }
QHeaderView { background: #18212d; }
QHeaderView::section {
    background: #18212d;
    color: #7f8fa4;
    border: none;
    border-bottom: 1px solid #22303f;
    padding: 7px 8px;
    font-size: 8pt;
    font-weight: 600;
}
QHeaderView::section:hover { background: #1d2836; color: #b9c7d8; }
QTableCornerButton::section { background: #18212d; border: none; }

QScrollBar:vertical { background: transparent; width: 11px; margin: 2px; }
QScrollBar::handle:vertical { background: #2b3a4d; border-radius: 4px; min-height: 28px; }
QScrollBar::handle:vertical:hover { background: #3a4d63; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QScrollBar:horizontal { background: transparent; height: 11px; margin: 2px; }
QScrollBar::handle:horizontal { background: #2b3a4d; border-radius: 4px; min-width: 28px; }
QScrollBar::handle:horizontal:hover { background: #3a4d63; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }

/* ---------- 传输条 ---------- */
QWidget#transferBar {
    background: #161e29;
    border: 1px solid #22303f;
    border-radius: 12px;
}
QLabel#transferLabel { color: #b9c7d8; }
QProgressBar {
    border: 1px solid #263445;
    border-radius: 8px;
    background: #111925;
    color: #cfdae8;
    text-align: center;
    min-height: 16px;
    max-height: 16px;
    font-size: 8pt;
}
QProgressBar::chunk {
    border-radius: 7px;
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                stop:0 #4c8dff, stop:1 #2f6feb);
}
QToolButton#cancelButton {
    border: 1px solid #2b3b4d;
    border-radius: 7px;
    padding: 5px 12px;
    background: #1a2331;
    color: #c2cfe0;
}
QToolButton#cancelButton:hover { background: #22303f; border-color: #3a4d63; }
QToolButton#cancelButton:disabled { color: #5d6b7e; border-color: #1f2b38; }

/* ---------- 状态栏 / 日志 ---------- */
QStatusBar { background: #141c26; border-top: 1px solid #22303f; color: #8695a9; }
QStatusBar::item { border: none; }
QLabel#countLabel { color: #6e7d92; padding-right: 8px; }

QDockWidget { color: #c2cfe0; }
QDockWidget::title {
    background: #18212d;
    padding: 6px 10px;
    border: 1px solid #22303f;
}
QPlainTextEdit#logView {
    background: #111925;
    color: #a9b8c9;
    border: none;
    font-family: "Consolas", "Microsoft YaHei UI";
    font-size: 8pt;
}

/* ---------- 对话框 ---------- */
QDialog { background: #161e29; }
QLabel { color: #cfdae8; }
QLabel#dialogTitle { font-size: 11pt; font-weight: 600; color: #e2ebf7; }
QLabel#dialogHint { color: #8695a9; }
QCheckBox { color: #c2cfe0; spacing: 6px; }
QPushButton {
    background: #1a2331;
    border: 1px solid #2b3b4d;
    border-radius: 7px;
    padding: 6px 18px;
    color: #c2cfe0;
}
QPushButton:hover { background: #22303f; border-color: #3a4d63; }
QPushButton:pressed { background: #26364a; }
QPushButton:default {
    background: #2f6feb;
    border-color: #2f6feb;
    color: #ffffff;
    font-weight: 600;
}
QPushButton:default:hover { background: #4c8dff; border-color: #4c8dff; }
QPushButton:disabled { color: #5d6b7e; background: #131b26; border-color: #1f2b38; }

/* ---------- 菜单 / 提示 ---------- */
QMenu {
    background: #141c26;
    border: 1px solid #263445;
    border-radius: 8px;
    padding: 6px;
}
QMenu::item { padding: 7px 24px 7px 12px; border-radius: 5px; color: #cfdae8; }
QMenu::item:selected { background: #1d3050; color: #e8f0fb; }
QMenu::item:disabled { color: #5d6b7e; }
QMenu::separator { height: 1px; background: #22303f; margin: 5px 8px; }
QToolTip {
    background: #22303f;
    color: #e2ebf7;
    border: none;
    padding: 5px 8px;
}

QSplitter::handle { background: transparent; }
QSplitter::handle:hover { background: #22303f; }
)");
}

} // namespace Theme