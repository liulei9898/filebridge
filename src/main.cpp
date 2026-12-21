#include <QApplication>
#include <QFont>
#include <QLocalServer>
#include <QLocalSocket>
#include <QStyleFactory>
#include <QVector>
#include <QWindow>

#include "entry.h"
#include "mainwindow.h"

namespace {

const char* const kStyleSheet = R"(
QMainWindow, QWidget#centralArea { background: #f2f5f9; }

QToolBar#mainToolBar {
    background: #ffffff;
    border: none;
    border-bottom: 1px solid #e3e9f1;
    padding: 6px 10px;
    spacing: 2px;
}
QToolBar#mainToolBar QToolButton {
    color: #33475b;
    background: transparent;
    border: none;
    border-radius: 6px;
    padding: 5px 10px;
    margin: 0 2px;
}
QToolBar#mainToolBar QToolButton:hover { background: #eaf2ff; }
QToolBar#mainToolBar QToolButton:pressed { background: #dbe8ff; }
QToolBar#mainToolBar QToolButton:checked { background: #e3edff; }
QToolBar#mainToolBar QToolButton:disabled { color: #a9b4c1; }
QToolBar::separator { background: #e8eef6; width: 1px; margin: 4px 8px; }

QWidget#panel {
    background: #ffffff;
    border: 1px solid #e3e9f1;
    border-radius: 8px;
}
QWidget#panelHeader {
    background: #f7f9fc;
    border-bottom: 1px solid #e8eef6;
    border-top-left-radius: 8px;
    border-top-right-radius: 8px;
}
QLabel#panelTitle { color: #1f2d3d; font-weight: 600; }

QToolButton#iconButton {
    border: none;
    background: transparent;
    border-radius: 5px;
    padding: 3px;
}
QToolButton#iconButton:hover { background: #e5eefa; }

QLineEdit, QSpinBox {
    border: 1px solid #dce4ee;
    border-radius: 5px;
    padding: 4px 8px;
    background: #ffffff;
    color: #22323f;
    selection-background-color: #2f6feb;
    selection-color: #ffffff;
}
QLineEdit:focus, QSpinBox:focus { border-color: #2f6feb; }
QLineEdit:disabled { background: #f4f6f9; color: #9aa6b4; }

QTableView {
    border: none;
    background: #ffffff;
    alternate-background-color: #fafbfe;
    selection-background-color: #e3edff;
    selection-color: #16233a;
    outline: none;
    color: #22323f;
}
QTableView::item { padding: 2px 6px; }
QHeaderView::section {
    background: #f7f9fc;
    color: #5a6b7e;
    border: none;
    border-bottom: 1px solid #e8eef6;
    padding: 6px 8px;
    font-weight: 600;
}
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: #c6d2e0; border-radius: 5px; min-height: 24px; }
QScrollBar::handle:vertical:hover { background: #a9bacd; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal { background: #c6d2e0; border-radius: 5px; min-width: 24px; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }

QWidget#transferBar {
    background: #ffffff;
    border: 1px solid #e3e9f1;
    border-radius: 8px;
}
QLabel#transferLabel { color: #33475b; }
QProgressBar {
    border: 1px solid #dce4ee;
    border-radius: 5px;
    background: #f4f7fb;
    color: #2b3a4a;
    text-align: center;
    min-height: 18px;
    max-height: 18px;
}
QProgressBar::chunk { background: #2f6feb; border-radius: 4px; }

QToolButton#cancelButton {
    border: 1px solid #dce4ee;
    border-radius: 6px;
    padding: 4px 10px;
    background: #ffffff;
    color: #33475b;
}
QToolButton#cancelButton:hover { background: #f2f6fc; }
QToolButton#cancelButton:disabled { color: #a9b4c1; }

QStatusBar { background: #ffffff; border-top: 1px solid #e3e9f1; color: #5a6b7e; }
QStatusBar::item { border: none; }
QLabel#countLabel { color: #7b8794; padding-right: 8px; }

QDockWidget { color: #33475b; }
QDockWidget::title { background: #f7f9fc; padding: 5px 8px; border: 1px solid #e3e9f1; }
QPlainTextEdit#logView {
    background: #fbfcfe;
    color: #3d4d5e;
    border: none;
    font-family: "Consolas", "Microsoft YaHei UI";
    font-size: 8pt;
}

QDialog { background: #ffffff; }
QLabel#dialogTitle { font-size: 11pt; font-weight: 600; color: #1f2d3d; }
QLabel#dialogHint { color: #6b7c93; }
QCheckBox { color: #33475b; }
QPushButton {
    background: #ffffff;
    border: 1px solid #d3dce8;
    border-radius: 6px;
    padding: 6px 16px;
    color: #33475b;
}
QPushButton:hover { background: #f3f7fd; }
QPushButton:default {
    background: #2f6feb;
    border-color: #2f6feb;
    color: #ffffff;
}
QPushButton:default:hover { background: #2a63d4; }

QMenu { background: #ffffff; border: 1px solid #e0e7f0; padding: 4px; }
QMenu::item { padding: 6px 22px 6px 12px; border-radius: 4px; color: #33475b; }
QMenu::item:selected { background: #eaf2ff; }
QMenu::separator { height: 1px; background: #eef2f7; margin: 4px 6px; }
QSplitter::handle { background: transparent; }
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

    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QFont font(QStringLiteral("Microsoft YaHei UI"), 9);
    font.setStyleStrategy(QFont::PreferAntialias);
    app.setFont(font);

    app.setStyleSheet(QString::fromUtf8(kStyleSheet));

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
    return app.exec();
}