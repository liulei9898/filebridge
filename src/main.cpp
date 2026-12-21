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
#include "i18n.h"
#include "mainwindow.h"
#include "theme.h"

namespace {

#ifdef Q_OS_WIN
HANDLE g_instanceMutex = nullptr;
#endif

} // namespace

// 供「切换语言后重启」使用：先释放互斥体，新进程才能正常启动
namespace InstanceGuard {
void release()
{
#ifdef Q_OS_WIN
    if (g_instanceMutex) {
        CloseHandle(g_instanceMutex);
        g_instanceMutex = nullptr;
    }
#endif
}
} // namespace InstanceGuard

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
    QApplication::setApplicationVersion(QStringLiteral("1.1.0"));

    Theme::init();
    I18n::init();

    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QFont font(QStringLiteral("Microsoft YaHei UI"), 9);
    font.setStyleStrategy(QFont::PreferAntialias);
    app.setFont(font);

    app.setStyleSheet(Theme::styleSheet());

    qRegisterMetaType<QVector<Entry>>("QVector<Entry>");
    qRegisterMetaType<Entry>("Entry");

    // 单实例：命名管道在部分 Qt 版本允许重复监听，因此用命名互斥体判定是否已有实例
    HANDLE instanceMutex = CreateMutexW(nullptr, FALSE, L"Local\\FileBridge.SingleInstance.v1");
    g_instanceMutex = instanceMutex;
    const bool primary = instanceMutex != nullptr && GetLastError() != ERROR_ALREADY_EXISTS;

    if (!primary) {
        // 已有实例在运行：唤醒它，本次启动不再开第二个窗口
        QLocalSocket probe;
        probe.connectToServer(QString::fromLatin1(kSingleInstanceKey));
        if (probe.waitForConnected(1000)) {
            probe.write("activate");
            probe.flush();
            probe.waitForBytesWritten(1000);
            probe.disconnectFromServer();
        }
        if (instanceMutex)
            CloseHandle(instanceMutex);
        return 0;
    }

    // 本地套接字只用于接收唤醒消息
    QLocalServer server;
    server.listen(QString::fromLatin1(kSingleInstanceKey));

    MainWindow window;
    QObject::connect(&server, &QLocalServer::newConnection, &window, [&server, &window] {
        while (QLocalSocket* socket = server.nextPendingConnection()) {
            QObject::connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
            socket->readAll();
            activateExistingWindow(window);
            socket->disconnectFromServer();
        }
    });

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
    const int code = app.exec();
    if (instanceMutex)
        CloseHandle(instanceMutex);
    return code;
}