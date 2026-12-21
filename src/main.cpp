#include <QApplication>
#include <QFont>
#include <QLocalServer>
#include <QLocalSocket>
#include <QStyleFactory>
#include <QVector>
#include <QWindow>

#ifdef Q_OS_WIN
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <dwmapi.h>
#  include <windows.h>
#endif

#include "entry.h"
#include "mainwindow.h"
#include "theme.h"

namespace {

const char* const kStyleSheet = R"(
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

// 单实例：已有实例在运行时，唤醒它的窗口并退出本次启动
static const char* const kSingleInstanceKey = "FileBridge.SingleInstance.v1";

static void activateExistingWindow(MainWindow& window)
{
    if (window.isMinimized())
        window.setWindowState(window.windowState() & ~Qt::WindowMinimized);
    window.showNormal();
    window.raise();
    window.activateWindow();
    if (QWindow* handle = window.windowHandle())
        handle->requestActivate();
}

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("FileBridge"));
    QApplication::setApplicationName(QStringLiteral("FileBridge"));
    QApplication::setApplicationVersion(QStringLiteral("1.0"));

    Theme::init();

    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QFont font(QStringLiteral("Microsoft YaHei UI"), 9);
    font.setStyleStrategy(QFont::PreferAntialias);
    app.setFont(font);

    app.setStyleSheet(Theme::isDark() ? Theme::darkStyleSheet() : QString::fromUtf8(kStyleSheet));

    qRegisterMetaType<QVector<Entry>>("QVector<Entry>");
    qRegisterMetaType<Entry>("Entry");

    // 先探测是否已有实例在运行
    {
        QLocalSocket probe;
        probe.connectToServer(QString::fromLatin1(kSingleInstanceKey));
        if (probe.waitForConnected(300)) {
            probe.write("activate");
            probe.flush();
            probe.waitForBytesWritten(300);
            probe.disconnectFromServer();
            return 0; // 交给已有实例，本次直接退出
        }
    }

    QLocalServer server;
    server.removeServer(QString::fromLatin1(kSingleInstanceKey)); // 清理上次崩溃残留
    const bool primary = server.listen(QString::fromLatin1(kSingleInstanceKey));

    MainWindow window;
    if (primary) {
        QObject::connect(&server, &QLocalServer::newConnection, &window, [&server, &window] {
            while (QLocalSocket* socket = server.nextPendingConnection()) {
                QObject::connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
                socket->readAll();
                activateExistingWindow(window);
                socket->disconnectFromServer();
            }
        });
    }

    window.show();
#ifdef Q_OS_WIN
    if (Theme::isDark()) {
        // 深色主题下让 Windows 标题栏同步变深（Win11 用 20，旧版用 19）
        const int enabled = 1;
        HWND hwnd = reinterpret_cast<HWND>(window.winId());
        if (FAILED(DwmSetWindowAttribute(hwnd, 20, &enabled, sizeof(enabled))))
            DwmSetWindowAttribute(hwnd, 19, &enabled, sizeof(enabled));
    }
#endif
    return app.exec();
}