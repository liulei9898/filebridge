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
    QApplication::setApplicationVersion(QStringLiteral("1.0.1"));

    Theme::init();

    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QFont font(QStringLiteral("Microsoft YaHei UI"), 9);
    font.setStyleStrategy(QFont::PreferAntialias);
    app.setFont(font);

    app.setStyleSheet(Theme::styleSheet());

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