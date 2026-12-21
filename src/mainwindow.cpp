#include "mainwindow.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QCursor>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QEventLoop>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QSplitter>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStyle>
#include <QStatusBar>
#include <QSystemTrayIcon>
#include <QTime>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidgetAction>
#include <QWindow>

#ifdef Q_OS_WIN
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <dwmapi.h>
#  include <windows.h>
#endif

#include "connectdialog.h"
#include "entrytablemodel.h"
#include "i18n.h"
#include "theme.h"
#include "fileview.h"
#include "sftpsession.h"
#include "sshworker.h"

namespace {

QVector<Entry> withoutParentRows(const QVector<Entry>& entries)
{
    QVector<Entry> result;
    for (const Entry& e : entries) {
        if (!e.isParent)
            result.append(e);
    }
    return result;
}

void removeLocalPath(const QString& path)
{
    QFileInfo info(path);
    if (info.isDir())
        QDir(path).removeRecursively();
    else
        QFile::remove(path);
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), m_settings("FileBridge", "FileBridge")
{
    migrateLegacySettings();
    buildUi();
    buildTray();

    m_worker = new SshWorker(this);
    connect(m_worker, &SshWorker::connected, this, &MainWindow::onConnected);
    connect(m_worker, &SshWorker::connectFailed, this, &MainWindow::onConnectFailed);
    connect(m_worker, &SshWorker::dirListed, this, &MainWindow::onDirListed);
    connect(m_worker, &SshWorker::opFailed, this, &MainWindow::onOpFailed);
    connect(m_worker, &SshWorker::opDone, this, &MainWindow::onOpDone);
    connect(m_worker, &SshWorker::transferBegin, this, &MainWindow::onTransferBegin);
    connect(m_worker, &SshWorker::transferFile, this, &MainWindow::onTransferFile);
    connect(m_worker, &SshWorker::transferProgress, this, &MainWindow::onTransferProgress);
    connect(m_worker, &SshWorker::transferEnd, this, &MainWindow::onTransferEnd);
    connect(m_worker, &SshWorker::logLine, this, &MainWindow::onLog);
    m_worker->start();

    const QString lastLocal = m_settings.value("ui/localPath").toString();
    loadLocal(lastLocal.isEmpty() ? QDir::homePath() : lastLocal);
    updateConnectionState();

    appendLog(I18n::t("就绪：请点击“连接”登录服务器"));
}

MainWindow::~MainWindow()
{
    if (m_worker) {
        m_worker->shutdown();
        m_worker->wait(5000);
    }
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    m_settings.setValue("ui/localPath", m_localPath);
    if (m_tray)
        m_tray->hide();
    if (m_worker) {
        m_worker->shutdown();
        m_worker->wait(3000);
    }
    QMainWindow::closeEvent(event);
}

void MainWindow::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::WindowStateChange && isMinimized())
        QTimer::singleShot(0, this, &MainWindow::hideToTray);
    QMainWindow::changeEvent(event);
}

void MainWindow::buildTray()
{
    if (!QSystemTrayIcon::isSystemTrayAvailable())
        return;

    m_tray = new QSystemTrayIcon(QIcon(":/icons/app.ico"), this);
    m_tray->setToolTip(I18n::t("FileBridge 文件桥 · 服务器文件传输"));

    auto* menu = new QMenu(this);
    QAction* showAct = menu->addAction(I18n::t("显示主窗口"));
    menu->addSeparator();
    QAction* quitAct = menu->addAction(I18n::t("退出"));
    connect(showAct, &QAction::triggered, this, &MainWindow::restoreFromTray);
    connect(quitAct, &QAction::triggered, qApp, &QApplication::quit);
    m_tray->setContextMenu(menu);

    connect(m_tray, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick)
                    restoreFromTray();
            });

    connect(qApp, &QApplication::aboutToQuit, m_tray, &QSystemTrayIcon::hide);
    m_tray->show();
}

void MainWindow::applyTheme(bool dark)
{
    Theme::setDark(dark);
    qApp->setStyleSheet(Theme::styleSheet());
    refreshIcons();
    applyDarkTitleBar();
    setStatus(dark ? I18n::t("已切换到深色皮肤") : I18n::t("已切换到浅色皮肤"));
}

void MainWindow::switchLanguage(const QString& code)
{
    if (code.isEmpty() || code == I18n::language())
        return;

    QSettings settings;
    settings.setValue("ui/language", code);
    settings.sync();

    setStatus(I18n::t("切换语言后程序会自动重启"));
    restartApp();
}

// 语言在界面构建时一次性生效，切换后重启进程最省事也最可靠
void MainWindow::restartApp()
{
    const QString exe = QCoreApplication::applicationFilePath();
    InstanceGuard::release(); // 先放掉单实例互斥体，否则新进程会立即退出
    QProcess::startDetached(exe, QStringList());
    QCoreApplication::quit();
}

void MainWindow::refreshIcons()
{
    const QList<QAction*> actions { m_actConnect, m_actDisconnect, m_actUpload, m_actDownload,
                                    m_actNewFolder, m_actNewFile, m_actRename, m_actDelete,
                                    m_actRefresh, m_actUp, m_actLog, m_actTheme, m_actLanguage };
    const QList<QString> names { "connect", "disconnect", "upload", "download",
                                 "newfolder", "newfile", "rename", "delete",
                                 "refresh", "up", "log", "theme", "language" };
    for (int i = 0; i < actions.size() && i < names.size(); ++i) {
        if (actions.at(i))
            actions.at(i)->setIcon(Theme::icon(names.at(i)));
    }

    if (m_cancelBtn)
        m_cancelBtn->setIcon(Theme::icon("cancel"));
    if (m_localBrowseBtn)
        m_localBrowseBtn->setIcon(Theme::icon("browse"));
    if (m_localUpBtn)
        m_localUpBtn->setIcon(Theme::icon("up"));
    if (m_remoteUpBtn)
        m_remoteUpBtn->setIcon(Theme::icon("up"));
    if (m_localRefreshBtn)
        m_localRefreshBtn->setIcon(Theme::icon("refresh"));
    if (m_remoteRefreshBtn)
        m_remoteRefreshBtn->setIcon(Theme::icon("refresh"));
    if (m_emptyIcon)
        m_emptyIcon->setPixmap(Theme::icon("folder").pixmap(64, 64));
    if (m_localModel)
        m_localModel->refreshIcons();
    if (m_remoteModel)
        m_remoteModel->refreshIcons();
}

void MainWindow::applyDarkTitleBar()
{
#ifdef Q_OS_WIN
    const int enabled = Theme::isDark() ? 1 : 0;
    HWND hwnd = reinterpret_cast<HWND>(winId());
    if (FAILED(DwmSetWindowAttribute(hwnd, 20, &enabled, sizeof(enabled))))
        DwmSetWindowAttribute(hwnd, 19, &enabled, sizeof(enabled));
#endif
}

void MainWindow::hideToTray()
{
    if (!m_tray || !m_tray->isVisible()) {
        showMinimized();
        return;
    }
    hide();
    if (!m_trayHintShown) {
        m_trayHintShown = true;
        m_tray->showMessage(I18n::t("FileBridge 仍在后台运行"),
                            I18n::t("已最小化到托盘，双击图标可恢复窗口。"),
                            QSystemTrayIcon::Information, 3000);
    }
}

void MainWindow::restoreFromTray()
{
    showNormal();
    raise();
    activateWindow();
    if (QWindow* handle = windowHandle())
        handle->requestActivate();
}

void MainWindow::migrateLegacySettings()
{
    // 旧版本（ServerUp）配置迁移一次，保留已保存的服务器与密码
    if (!m_settings.value("profile/host").toString().isEmpty())
        return;
    QSettings legacy("ServerUp", "ServerUp");
    const QStringList keys = legacy.allKeys();
    if (keys.isEmpty())
        return;
    for (const QString& key : keys)
        m_settings.setValue(key, legacy.value(key));
    m_settings.sync();
}

void MainWindow::buildUi()
{
    setWindowTitle(I18n::t("FileBridge 文件桥 · 服务器文件传输"));
    setWindowIcon(QIcon(":/icons/app.ico"));
    resize(1220, 780);

    buildToolbar();

    auto* central = new QWidget(this);
    central->setObjectName("centralArea");
    auto* vbox = new QVBoxLayout(central);
    vbox->setContentsMargins(12, 10, 12, 10);
    vbox->setSpacing(8);

    auto* splitter = new QSplitter(Qt::Horizontal, central);
    splitter->setChildrenCollapsible(false);
    splitter->setHandleWidth(10);
    auto* localPanel = buildPanel(false);
    auto* remotePanel = buildPanel(true);
    splitter->addWidget(localPanel);
    splitter->addWidget(remotePanel);
    splitter->setSizes({ 560, 620 });
    vbox->addWidget(splitter, 1);

    // 面板与传输条加极轻的投影，形成卡片层次
    const auto applyShadow = [](QWidget* target) {
        auto* effect = new QGraphicsDropShadowEffect(target);
        effect->setBlurRadius(20);
        effect->setOffset(0, 2);
        effect->setColor(QColor(23, 43, 77, 20));
        target->setGraphicsEffect(effect);
    };
    applyShadow(localPanel);
    applyShadow(remotePanel);

    // 传输进度条区域
    auto* transferBar = new QWidget(central);
    transferBar->setObjectName("transferBar");
    auto* hbox = new QHBoxLayout(transferBar);
    hbox->setContentsMargins(12, 8, 12, 8);
    hbox->setSpacing(12);

    m_transferLabel = new QLabel(I18n::t("就绪"), transferBar);
    m_transferLabel->setObjectName("transferLabel");
    m_transferLabel->setMinimumWidth(210);
    hbox->addWidget(m_transferLabel);

    m_progress = new QProgressBar(transferBar);
    m_progress->setRange(0, 1000);
    m_progress->setValue(0);
    m_progress->setTextVisible(true);
    m_progress->setFormat(QStringLiteral("0 B / 0 B"));
    hbox->addWidget(m_progress, 1);

    m_cancelBtn = new QToolButton(transferBar);
    m_cancelBtn->setObjectName("cancelButton");
    m_cancelBtn->setText(I18n::t("取消"));
    m_cancelBtn->setIcon(Theme::icon("cancel"));
    m_cancelBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_cancelBtn->setEnabled(false);
    connect(m_cancelBtn, &QToolButton::clicked, this, [this] {
        if (m_worker)
            m_worker->requestCancel();
        m_cancelBtn->setEnabled(false);
        setStatus(I18n::t("正在取消当前传输…"));
    });
    hbox->addWidget(m_cancelBtn);

    vbox->addWidget(transferBar);
    applyShadow(transferBar);
    setCentralWidget(central);

    m_statusLabel = new QLabel(I18n::t("未连接"), this);
    m_countLabel = new QLabel(this);
    m_countLabel->setObjectName("countLabel");
    statusBar()->addWidget(m_statusLabel, 1);
    statusBar()->addPermanentWidget(m_countLabel);
    statusBar()->setSizeGripEnabled(true);

    // 日志面板
    m_logDock = new QDockWidget(I18n::t("传输日志"), this);
    m_logDock->setObjectName("logDock");
    m_logDock->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::RightDockWidgetArea);
    m_log = new QPlainTextEdit(m_logDock);
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(3000);
    m_log->setObjectName("logView");
    m_logDock->setWidget(m_log);
    addDockWidget(Qt::BottomDockWidgetArea, m_logDock);
    m_logDock->setMaximumHeight(170);
    m_logDock->hide();
    connect(m_logDock, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        if (m_actLog)
            m_actLog->setChecked(visible);
    });
}

void MainWindow::buildToolbar()
{
    auto* toolbar = new QToolBar(I18n::t("主工具栏"), this);
    toolbar->setObjectName("mainToolBar");
    toolbar->setMovable(false);
    toolbar->setFloatable(false);
    toolbar->setIconSize(QSize(22, 22));
    toolbar->setToolButtonStyle(Qt::ToolButtonIconOnly);
    addToolBar(Qt::TopToolBarArea, toolbar);

    m_actConnect = new QAction(Theme::icon("connect"), I18n::t("连接"), this);
    m_actConnect->setToolTip(I18n::t("连接远程服务器 (Ctrl+N)"));
    m_actConnect->setShortcut(QKeySequence("Ctrl+N"));

    m_actDisconnect = new QAction(Theme::icon("disconnect"), I18n::t("断开"), this);
    m_actDisconnect->setToolTip(I18n::t("断开当前连接"));

    m_actUpload = new QAction(Theme::icon("upload"), I18n::t("上传"), this);
    m_actUpload->setToolTip(I18n::t("把左侧选中的文件/文件夹上传到当前远程目录 (Ctrl+U)\n按住 Shift 点击 = 强制覆盖"));
    m_actUpload->setShortcut(QKeySequence("Ctrl+U"));

    m_actDownload = new QAction(Theme::icon("download"), I18n::t("下载"), this);
    m_actDownload->setToolTip(I18n::t("把右侧选中的文件/文件夹下载到当前本地目录 (Ctrl+D)\n按住 Shift 点击 = 强制覆盖"));
    m_actDownload->setShortcut(QKeySequence("Ctrl+D"));

    m_actNewFolder = new QAction(Theme::icon("newfolder"), I18n::t("新建文件夹"), this);
    m_actNewFolder->setToolTip(I18n::t("在当前目录新建文件夹"));
    m_actNewFile = new QAction(Theme::icon("newfile"), I18n::t("新建文件"), this);
    m_actNewFile->setToolTip(I18n::t("在当前目录新建一个空文件"));
    m_actCut = new QAction(I18n::t("剪切"), this);
    m_actCut->setToolTip(I18n::t("剪切远程文件/文件夹，再到目标目录粘贴即完成移动"));
    m_actPaste = new QAction(I18n::t("粘贴到当前目录"), this);
    m_actRename = new QAction(Theme::icon("rename"), I18n::t("重命名"), this);
    m_actRename->setToolTip(I18n::t("重命名选中的文件/文件夹"));
    m_actDelete = new QAction(Theme::icon("delete"), I18n::t("删除"), this);
    m_actDelete->setToolTip(I18n::t("删除选中的文件/文件夹（文件夹递归删除）"));
    m_actRefresh = new QAction(Theme::icon("refresh"), I18n::t("刷新"), this);
    m_actRefresh->setShortcut(QKeySequence("F5"));
    m_actRefresh->setToolTip(I18n::t("刷新当前目录 (F5)"));
    m_actUp = new QAction(Theme::icon("up"), I18n::t("上级目录"), this);
    m_actUp->setToolTip(I18n::t("返回上级目录"));

    m_actLog = new QAction(Theme::icon("log"), I18n::t("日志"), this);
    m_actLog->setCheckable(true);
    m_actLog->setToolTip(I18n::t("显示/隐藏传输日志"));
    m_actLog->setChecked(false);
    connect(m_actLog, &QAction::toggled, this, [this](bool checked) {
        if (m_logDock)
            m_logDock->setVisible(checked);
    });

    toolbar->addAction(m_actConnect);
    toolbar->addAction(m_actDisconnect);
    toolbar->addSeparator();
    toolbar->addAction(m_actUpload);
    toolbar->addAction(m_actDownload);
    toolbar->addSeparator();
    toolbar->addAction(m_actNewFolder);
    toolbar->addAction(m_actNewFile);
    toolbar->addAction(m_actRename);
    toolbar->addAction(m_actDelete);
    toolbar->addSeparator();
    toolbar->addAction(m_actRefresh);
    toolbar->addAction(m_actUp);
    toolbar->addSeparator();
    toolbar->addAction(m_actLog);

    m_actTheme = new QAction(Theme::icon("theme"), I18n::t("皮肤"), this);
    m_actTheme->setToolTip(I18n::t("切换深色/浅色皮肤"));
    connect(m_actTheme, &QAction::triggered, this, [this] { applyTheme(!Theme::isDark()); });
    toolbar->addAction(m_actTheme);

    m_actLanguage = new QAction(Theme::icon("language"), I18n::t("语言"), this);
    m_actLanguage->setToolTip(I18n::t("切换语言后程序会自动重启"));
    {
        auto* langMenu = new QMenu(this);
        for (const QString& code : I18n::available()) {
            QAction* item = langMenu->addAction(I18n::nameOf(code));
            item->setCheckable(true);
            item->setChecked(code == I18n::language());
            item->setData(code);
            connect(item, &QAction::triggered, this, [this, code] { switchLanguage(code); });
        }
        m_actLanguage->setMenu(langMenu);
        // 工具栏按钮默认是 DelayedPopup，这里改成点击即弹出语言列表
        connect(m_actLanguage, &QAction::triggered, this, [this] {
            if (QMenu* menu = m_actLanguage->menu())
                menu->popup(QCursor::pos());
        });
    }
    toolbar->addAction(m_actLanguage);

    // 左端品牌区
    auto* brand = new QWidget(toolbar);
    auto* brandLayout = new QHBoxLayout(brand);
    brandLayout->setContentsMargins(2, 0, 10, 0);
    brandLayout->setSpacing(7);
    auto* logo = new QLabel(brand);
    logo->setPixmap(QIcon(":/icons/app.ico").pixmap(22, 22));
    auto* brandTitle = new QLabel(QStringLiteral("FileBridge"), brand);
    brandTitle->setObjectName("brandTitle");
    auto* brandSub = new QLabel(I18n::t("文件桥"), brand);
    brandSub->setObjectName("brandSub");
    brandLayout->addWidget(logo);
    brandLayout->addWidget(brandTitle);
    brandLayout->addWidget(brandSub);
    auto* brandAction = new QWidgetAction(toolbar);
    brandAction->setDefaultWidget(brand);
    toolbar->insertAction(toolbar->actions().value(0), brandAction);
    toolbar->insertSeparator(toolbar->actions().value(1));

    // 「连接」作为主操作按钮，保留文字以便识别
    if (QWidget* connectBtn = toolbar->widgetForAction(m_actConnect)) {
        connectBtn->setObjectName("primaryAction");
        if (auto* button = qobject_cast<QToolButton*>(connectBtn))
            button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    }

    connect(m_actConnect, &QAction::triggered, this, &MainWindow::onConnect);
    connect(m_actDisconnect, &QAction::triggered, this, &MainWindow::onDisconnect);
    connect(m_actUpload, &QAction::triggered, this, &MainWindow::onUpload);
    connect(m_actDownload, &QAction::triggered, this, &MainWindow::onDownload);
    connect(m_actNewFolder, &QAction::triggered, this, &MainWindow::onNewFolder);
    connect(m_actNewFile, &QAction::triggered, this, &MainWindow::onNewFile);
    connect(m_actCut, &QAction::triggered, this, &MainWindow::onCut);
    connect(m_actPaste, &QAction::triggered, this, &MainWindow::onPaste);
    connect(m_actRename, &QAction::triggered, this, &MainWindow::onRename);
    connect(m_actDelete, &QAction::triggered, this, &MainWindow::onDelete);
    connect(m_actRefresh, &QAction::triggered, this, &MainWindow::onRefresh);
    connect(m_actUp, &QAction::triggered, this, &MainWindow::onGoUp);
}

QWidget* MainWindow::buildEmptyState(QWidget* parent)
{
    auto* page = new QWidget(parent);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(8);
    layout->addStretch(1);

    auto* icon = new QLabel(page);
    icon->setPixmap(Theme::icon("folder").pixmap(64, 64));
    icon->setAlignment(Qt::AlignCenter);
    m_emptyIcon = icon;
    layout->addWidget(icon);

    auto* title = new QLabel(I18n::t("尚未连接服务器"), page);
    title->setObjectName("emptyTitle");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    auto* hint = new QLabel(I18n::t("填写主机地址与账号后，即可在线浏览、上传与下载文件"), page);
    hint->setObjectName("emptyHint");
    hint->setAlignment(Qt::AlignCenter);
    layout->addWidget(hint);

    layout->addSpacing(6);
    auto* btn = new QPushButton(I18n::t("连接服务器"), page);
    btn->setObjectName("primaryButton");
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFixedWidth(132);
    connect(btn, &QPushButton::clicked, this, &MainWindow::onConnect);

    auto* row = new QHBoxLayout;
    row->addStretch(1);
    row->addWidget(btn);
    row->addStretch(1);
    layout->addLayout(row);
    layout->addStretch(1);
    return page;
}

QWidget* MainWindow::buildPanel(bool remote)
{
    auto* panel = new QWidget(this);
    panel->setObjectName("panel");

    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto* header = new QWidget(panel);
    header->setObjectName("panelHeader");
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(10, 7, 8, 7);
    headerLayout->setSpacing(6);

    auto* title = new QLabel(remote ? I18n::t("远程服务器") : I18n::t("本地电脑"), header);
    title->setObjectName("panelTitle");
    title->setMinimumWidth(76);
    headerLayout->addWidget(title);

    auto* pathEdit = new QLineEdit(header);
    if (remote) {
        pathEdit->setPlaceholderText(I18n::t("连接后显示远程目录，例如 /root"));
        pathEdit->setEnabled(false);
    }
    headerLayout->addWidget(pathEdit, 1);

    QToolButton* browseBtn = nullptr;
    if (!remote) {
        browseBtn = new QToolButton(header);
        browseBtn->setObjectName("iconButton");
        browseBtn->setIcon(Theme::icon("browse"));
        browseBtn->setToolTip(I18n::t("浏览本地文件夹 (Ctrl+B)"));
        browseBtn->setAutoRaise(true);
        browseBtn->setShortcut(QKeySequence("Ctrl+B"));
        headerLayout->addWidget(browseBtn);
        m_localBrowseBtn = browseBtn;
        connect(browseBtn, &QToolButton::clicked, this, &MainWindow::chooseLocalFolder);
    }

    auto* upBtn = new QToolButton(header);
    upBtn->setObjectName("iconButton");
    upBtn->setIcon(Theme::icon("up"));
    upBtn->setToolTip(I18n::t("上级目录"));
    upBtn->setAutoRaise(true);
    if (remote)
        upBtn->setEnabled(false);
    headerLayout->addWidget(upBtn);

    auto* refreshBtn = new QToolButton(header);
    refreshBtn->setObjectName("iconButton");
    refreshBtn->setIcon(Theme::icon("refresh"));
    refreshBtn->setToolTip(I18n::t("刷新"));
    refreshBtn->setAutoRaise(true);
    if (remote)
        refreshBtn->setEnabled(false);
    headerLayout->addWidget(refreshBtn);

    QLabel* badge = nullptr;
    if (remote) {
        badge = new QLabel(I18n::t("未连接"), header);
        badge->setObjectName("remoteBadge");
        headerLayout->addSpacing(2);
        headerLayout->addWidget(badge);
    }

    layout->addWidget(header);

    auto* view = new FileView(remote, panel);
    auto* model = new EntryTableModel(remote, view);
    view->setModel(model);
    view->setSortingEnabled(true);
    view->horizontalHeader()->setSectionResizeMode(EntryTableModel::NameColumn, QHeaderView::Stretch);
    view->horizontalHeader()->setSectionResizeMode(EntryTableModel::PermsColumn, QHeaderView::Fixed);
    if (remote) {
        m_remoteStack = new QStackedWidget(panel);
        m_remoteStack->addWidget(view);
        m_remoteStack->addWidget(buildEmptyState(m_remoteStack));
        m_remoteStack->setCurrentIndex(1);
        layout->addWidget(m_remoteStack, 1);
    } else {
        layout->addWidget(view, 1);
    }

    if (remote) {
        m_remoteView = view;
        m_remoteModel = model;
        m_remotePathEdit = pathEdit;
        m_remoteUpBtn = upBtn;
        m_remoteRefreshBtn = refreshBtn;
        m_remoteBadge = badge;
        view->setDragOutProvider([this](const QStringList& paths) { return prepareRemoteDragOut(paths); });
    } else {
        m_localView = view;
        m_localModel = model;
        m_localPathEdit = pathEdit;
        m_localUpBtn = upBtn;
        m_localRefreshBtn = refreshBtn;
    }

    connect(pathEdit, &QLineEdit::returnPressed, this, [this, remote, pathEdit] {
        const QString text = pathEdit->text().trimmed();
        if (text.isEmpty())
            return;
        if (remote) {
            if (m_connected)
                loadRemote(text);
        } else {
            loadLocal(text);
        }
    });

    connect(upBtn, &QToolButton::clicked, this, [this, remote] {
        if (remote) {
            if (m_connected)
                loadRemote(SshSession::parentRemote(m_remotePath));
        } else {
            QDir dir(m_localPath);
            if (dir.cdUp())
                loadLocal(dir.absolutePath());
        }
    });

    connect(refreshBtn, &QToolButton::clicked, this, [this, remote] {
        if (remote) {
            if (m_connected)
                loadRemote(m_remotePath);
        } else {
            loadLocal(m_localPath);
        }
    });

    connect(view, &FileView::entryActivated, this,
            remote ? &MainWindow::onRemoteActivated : &MainWindow::onLocalActivated);
    connect(view, &FileView::droppedOnRemote, this, &MainWindow::onDroppedOnRemote);
    connect(view, &FileView::droppedOnLocal, this, &MainWindow::onDroppedOnLocal);

    view->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(view, &QWidget::customContextMenuRequested, this, [this, view](const QPoint& pos) {
        showContextMenu(view, pos);
    });
    connect(view, &QTableView::clicked, this, [this, view] { m_activeView = view; });

    return panel;
}

void MainWindow::loadLocal(const QString& dir)
{
    QDir directory(dir.isEmpty() ? QDir::homePath() : dir);
    if (!directory.exists()) {
        setStatus(I18n::t("本地目录不存在：%1").arg(dir));
        return;
    }

    const QString path = QDir::cleanPath(directory.absolutePath());
    QVector<Entry> entries;

    QDir up(path);
    if (up.cdUp()) {
        Entry parent;
        parent.name = QStringLiteral("..");
        parent.path = QDir::cleanPath(up.absolutePath());
        parent.isDir = true;
        parent.isParent = true;
        entries.append(parent);
    }

    const QFileInfoList infos = directory.entryInfoList(
        QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
        QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);
    for (const QFileInfo& info : infos) {
        Entry e;
        e.name = info.fileName();
        e.path = info.absoluteFilePath();
        e.isDir = info.isDir();
        e.size = e.isDir ? 0 : info.size();
        e.modified = info.lastModified();
        if (info.isSymLink())
            e.perms = I18n::t("链接");
        entries.append(e);
    }

    m_localModel->setEntries(entries);
    m_localPath = path;
    m_localPathEdit->setText(QDir::toNativeSeparators(path));
    updateCounts();
}

void MainWindow::loadRemote(const QString& dir)
{
    if (!m_connected)
        return;
    SshTask task;
    task.kind = SshTask::List;
    task.path = dir;
    m_worker->enqueue(task);
}

void MainWindow::onDirListed(const QString& path, const QVector<Entry>& entries)
{
    QVector<Entry> all;
    if (path != "/") {
        Entry parent;
        parent.name = QStringLiteral("..");
        parent.path = SshSession::parentRemote(path);
        parent.isDir = true;
        parent.isParent = true;
        all.append(parent);
    }
    all += entries;

    m_remoteModel->setEntries(all);
    m_remotePath = path;
    m_remotePathEdit->setText(path);
    updateCounts();
}

void MainWindow::updateConnectionState()
{
    const bool online = m_connected;
    m_actConnect->setEnabled(!online && !m_connecting);
    m_actDisconnect->setEnabled(online);
    m_actUpload->setEnabled(online);
    m_actDownload->setEnabled(online);
    m_actCut->setEnabled(online);
    m_actPaste->setEnabled(online && !m_remoteClipboard.isEmpty());
    m_remoteView->setEnabled(online);
    m_remotePathEdit->setEnabled(online);
    m_remoteUpBtn->setEnabled(online);
    m_remoteRefreshBtn->setEnabled(online);
    if (m_remoteBadge) {
        m_remoteBadge->setText(online ? I18n::t("已连接")
                                      : (m_connecting ? I18n::t("连接中…") : I18n::t("未连接")));
        m_remoteBadge->setProperty("online", online);
        m_remoteBadge->style()->unpolish(m_remoteBadge);
        m_remoteBadge->style()->polish(m_remoteBadge);
    }
    if (m_remoteStack)
        m_remoteStack->setCurrentIndex(online ? 0 : 1);
    if (!online) {
        m_remoteModel->setEntries({});
        m_remotePath.clear();
        m_remotePathEdit->clear();
    }
    updateCounts();
}

void MainWindow::updateCounts()
{
    const int localCount = m_localModel ? qMax(0, m_localModel->rowCount() - 1) : 0;
    const int remoteCount = m_connected && m_remoteModel ? qMax(0, m_remoteModel->rowCount() - (m_remotePath != "/" ? 1 : 0)) : 0;
    m_countLabel->setText(I18n::t("本地 %1 项 · 远程 %2 项").arg(localCount).arg(remoteCount));
}

void MainWindow::setStatus(const QString& text)
{
    m_statusLabel->setText(text);
}

void MainWindow::appendLog(const QString& line)
{
    if (!m_log)
        return;
    m_log->appendPlainText(QStringLiteral("[%1] %2").arg(QTime::currentTime().toString("HH:mm:ss"), line));
}

void MainWindow::onLog(const QString& line)
{
    appendLog(line);
}

void MainWindow::onConnect()
{
    ConnectDialog dialog(&m_settings, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    m_connecting = true;
    updateConnectionState();
    setStatus(I18n::t("正在连接 %1@%2 …").arg(dialog.user(), dialog.host()));

    SshTask task;
    task.kind = SshTask::Connect;
    task.host = dialog.host();
    task.port = dialog.port();
    task.user = dialog.user();
    task.password = dialog.password();
    m_worker->enqueue(task);
}

void MainWindow::onConnected(const QString& home, const QString& fingerprint)
{
    m_connecting = false;
    m_connected = true;

    const QString host = m_settings.value("profile/host").toString();
    const QString key = QStringLiteral("hostkey/") + host;
    const QString saved = m_settings.value(key).toString();

    if (saved.isEmpty()) {
        m_settings.setValue(key, fingerprint);
    } else if (saved != fingerprint) {
        const auto answer = QMessageBox::warning(
            this, I18n::t("主机指纹变化"),
            I18n::t("服务器 %1 的主机指纹与本机记录不一致。\n\n本机记录：%2\n当前指纹：%3\n\n"
                    "可能是服务器重装系统，也可能是网络被劫持。是否继续连接？")
                .arg(host, saved, fingerprint),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) {
            SshTask task;
            task.kind = SshTask::Disconnect;
            m_worker->enqueue(task);
            m_connected = false;
            updateConnectionState();
            setStatus(I18n::t("已取消连接：主机指纹不匹配"));
            return;
        }
        m_settings.setValue(key, fingerprint);
    }

    updateConnectionState();
    setStatus(I18n::t("已连接 %1@%2").arg(m_settings.value("profile/user").toString(), host));
    appendLog(I18n::t("远程主目录：%1").arg(home));
    loadRemote(home);
}

void MainWindow::onConnectFailed(const QString& error)
{
    m_connecting = false;
    m_connected = false;
    updateConnectionState();
    setStatus(I18n::t("连接失败"));
    appendLog(I18n::t("连接失败：%1").arg(error));
    QMessageBox::critical(this, I18n::t("连接失败"), error);
}

void MainWindow::onDisconnect()
{
    if (!m_connected && !m_connecting)
        return;
    SshTask task;
    task.kind = SshTask::Disconnect;
    m_worker->enqueue(task);
    m_connected = false;
    m_connecting = false;
    updateConnectionState();
    setStatus(I18n::t("已断开连接"));
}

void MainWindow::onUpload()
{
    if (!m_connected)
        return;
    QStringList paths;
    for (const Entry& e : withoutParentRows(m_localView->selectedEntries()))
        paths.append(e.path);
    if (paths.isEmpty()) {
        setStatus(I18n::t("请先在左侧选择要上传的文件或文件夹"));
        return;
    }
    uploadPaths(paths);
}

void MainWindow::onDownload()
{
    if (!m_connected)
        return;
    QStringList paths;
    for (const Entry& e : withoutParentRows(m_remoteView->selectedEntries()))
        paths.append(e.path);
    if (paths.isEmpty()) {
        setStatus(I18n::t("请先在右侧选择要下载的文件或文件夹"));
        return;
    }
    downloadPaths(paths);
}

void MainWindow::uploadPaths(const QStringList& localPaths, const QString& targetDir)
{
    if (!m_connected || localPaths.isEmpty()) {
        if (!m_connected)
            setStatus(I18n::t("尚未连接服务器，无法上传"));
        return;
    }
    const QString remoteDir = targetDir.isEmpty() ? m_remotePath : targetDir;
    SshTask task;
    task.kind = SshTask::Upload;
    task.items = localPaths;
    task.remoteDir = remoteDir;
    // 按住 Shift 上传 = 强制覆盖，不做续传/跳过判断
    task.forceOverwrite = QApplication::keyboardModifiers().testFlag(Qt::ShiftModifier);
    m_worker->enqueue(task);
    setStatus(task.forceOverwrite
                  ? I18n::t("正在覆盖上传 %1 个项目到 %2 …").arg(localPaths.size()).arg(remoteDir)
                  : I18n::t("正在上传 %1 个项目到 %2 …").arg(localPaths.size()).arg(remoteDir));
}

void MainWindow::downloadPaths(const QStringList& remotePaths, const QString& targetDir)
{
    if (!m_connected || remotePaths.isEmpty())
        return;
    const QString localDir = targetDir.isEmpty() ? m_localPath : targetDir;
    SshTask task;
    task.kind = SshTask::Download;
    task.items = remotePaths;
    task.localDir = localDir;
    // 按住 Shift 下载 = 强制覆盖，不做续传/跳过判断
    task.forceOverwrite = QApplication::keyboardModifiers().testFlag(Qt::ShiftModifier);
    m_worker->enqueue(task);
    setStatus(task.forceOverwrite
                  ? I18n::t("正在覆盖下载 %1 个项目到 %2 …").arg(remotePaths.size()).arg(localDir)
                  : I18n::t("正在下载 %1 个项目到 %2 …").arg(remotePaths.size()).arg(QDir::toNativeSeparators(localDir)));
}

QStringList MainWindow::prepareRemoteDragOut(const QStringList& remotePaths)
{
    if (!m_connected || remotePaths.isEmpty())
        return {};

    const QString dir = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation))
                            .filePath(QStringLiteral("FileBridge/drag-%1").arg(QDateTime::currentMSecsSinceEpoch()));
    QDir().mkpath(dir);

    SshTask task;
    task.kind = SshTask::Download;
    task.items = remotePaths;
    task.localDir = dir;

    setStatus(I18n::t("正在为拖出准备文件副本…"));
    bool ok = false;
    QEventLoop loop;
    const QMetaObject::Connection c1 = connect(m_worker, &SshWorker::transferEnd, this,
                                               [&](bool success) { ok = success; loop.quit(); });
    const QMetaObject::Connection c2 = connect(m_worker, &SshWorker::opFailed, this,
                                               [&](const QString&) { ok = false; loop.quit(); });
    m_worker->enqueue(task);
    loop.exec();
    disconnect(c1);
    disconnect(c2);

    if (!ok) {
        setStatus(I18n::t("拖出失败：未能准备文件副本"));
        return {};
    }

    QStringList locals;
    for (const QString& remote : remotePaths) {
        const QString local = QDir(dir).filePath(remote.section('/', -1));
        if (QFileInfo::exists(local))
            locals.append(local);
    }
    setStatus(I18n::t("已准备 %1 个副本，可复制到目标位置").arg(locals.size()));
    return locals;
}

void MainWindow::onLocalActivated(const Entry& entry)
{
    if (entry.isDir)
        loadLocal(entry.path);
    else
        QDesktopServices::openUrl(QUrl::fromLocalFile(entry.path));
}

void MainWindow::onRemoteActivated(const Entry& entry)
{
    if (!m_connected)
        return;
    if (entry.isDir)
        loadRemote(entry.path);
    else
        downloadPaths({ entry.path });
}

void MainWindow::onDroppedOnRemote(const QStringList& paths, bool fromRemote, const QString& targetDir)
{
    if (!m_connected) {
        setStatus(I18n::t("尚未连接服务器，无法上传"));
        return;
    }
    const QString remoteDir = targetDir.isEmpty() ? m_remotePath : targetDir;

    if (fromRemote) {
        SshTask task;
        task.kind = SshTask::Move;
        task.items = paths;
        task.remoteDir = remoteDir;
        m_worker->enqueue(task);
        return;
    }
    uploadPaths(paths, remoteDir);
}

void MainWindow::onDroppedOnLocal(const QStringList& remotePaths, const QString& targetDir)
{
    downloadPaths(remotePaths, targetDir);
}

void MainWindow::onNewFolder()
{
    FileView* view = activeView();
    bool ok = false;
    const QString name = QInputDialog::getText(this, I18n::t("新建文件夹"), I18n::t("文件夹名称："),
                                               QLineEdit::Normal, I18n::t("新建文件夹"), &ok)
                             .trimmed();
    if (!ok || name.isEmpty())
        return;

    if (view == m_remoteView) {
        if (!m_connected)
            return;
        SshTask task;
        task.kind = SshTask::Mkdir;
        task.path = SshSession::joinRemote(m_remotePath, name);
        m_worker->enqueue(task);
    } else {
        QDir dir(m_localPath);
        if (!dir.mkdir(name))
            QMessageBox::warning(this, I18n::t("新建失败"), I18n::t("无法创建文件夹：%1").arg(name));
        loadLocal(m_localPath);
    }
}

void MainWindow::onNewFile()
{
    FileView* view = activeView();
    bool ok = false;
    QString name = QInputDialog::getText(this, I18n::t("新建文件"), I18n::t("文件名："),
                                         QLineEdit::Normal, I18n::t("新建文件.txt"), &ok)
                       .trimmed();
    if (!ok || name.isEmpty())
        return;
    // 只允许文件名，不含目录分隔符
    name.replace('/', '_');
    name.replace('\\', '_');

    if (view == m_remoteView) {
        if (!m_connected)
            return;
        SshTask task;
        task.kind = SshTask::NewFile;
        task.path = SshSession::joinRemote(m_remotePath, name);
        m_worker->enqueue(task);
    } else {
        QFile file(QDir(m_localPath).filePath(name));
        if (file.exists()) {
            QMessageBox::warning(this, I18n::t("新建失败"), I18n::t("文件已存在：%1").arg(name));
            return;
        }
        if (!file.open(QIODevice::WriteOnly)) {
            QMessageBox::warning(this, I18n::t("新建失败"), I18n::t("无法创建文件：%1").arg(name));
            return;
        }
        file.close();
        appendLog(I18n::t("已创建本地文件 %1").arg(name));
        loadLocal(m_localPath);
    }
}

void MainWindow::onCut()
{
    if (activeView() != m_remoteView) {
        setStatus(I18n::t("剪切/移动用于服务器文件，本地请直接拖动"));
        return;
    }
    QVector<Entry> selection = withoutParentRows(m_remoteView->selectedEntries());
    if (selection.isEmpty()) {
        setStatus(I18n::t("请先在右侧选择要移动的文件或文件夹"));
        return;
    }
    m_remoteClipboard.clear();
    for (const Entry& e : selection)
        m_remoteClipboard.append(e.path);
    updateConnectionState();
    setStatus(I18n::t("已剪切 %1 项，请进入目标目录后右键“粘贴到当前目录”").arg(m_remoteClipboard.size()));
}

void MainWindow::onPaste()
{
    if (!m_connected)
        return;
    if (m_remoteClipboard.isEmpty()) {
        setStatus(I18n::t("剪贴板为空：请先在右侧右键“剪切”要移动的项目"));
        return;
    }
    SshTask task;
    task.kind = SshTask::Move;
    task.items = m_remoteClipboard;
    task.remoteDir = m_remotePath;
    m_worker->enqueue(task);
    m_remoteClipboard.clear();
    updateConnectionState();
    setStatus(I18n::t("正在移动到 %1 …").arg(m_remotePath));
}

void MainWindow::onRename()
{
    FileView* view = activeView();
    const QVector<Entry> selection = withoutParentRows(view->selectedEntries());
    if (selection.size() != 1) {
        setStatus(I18n::t("请选择一个项目后再重命名"));
        return;
    }
    const Entry entry = selection.first();

    bool ok = false;
    const QString newName = QInputDialog::getText(this, I18n::t("重命名"), I18n::t("新名称："),
                                                  QLineEdit::Normal, entry.name, &ok)
                                .trimmed();
    if (!ok || newName.isEmpty() || newName == entry.name)
        return;

    if (view == m_remoteView) {
        SshTask task;
        task.kind = SshTask::Rename;
        task.path = entry.path;
        task.path2 = SshSession::joinRemote(SshSession::parentRemote(entry.path), newName);
        m_worker->enqueue(task);
    } else {
        QDir dir(QFileInfo(entry.path).absolutePath());
        if (!dir.rename(entry.name, newName))
            QMessageBox::warning(this, I18n::t("重命名失败"), newName);
        loadLocal(m_localPath);
    }
}

void MainWindow::onDelete()
{
    FileView* view = activeView();
    const QVector<Entry> selection = withoutParentRows(view->selectedEntries());
    if (selection.isEmpty()) {
        setStatus(I18n::t("请先选择要删除的项目"));
        return;
    }
    const bool remote = (view == m_remoteView);
    if (remote && !m_connected)
        return;

    const auto answer = QMessageBox::question(
        this, I18n::t("确认删除"),
        I18n::t("确定要删除%1上的 %2 个项目吗？此操作不可恢复。")
            .arg(remote ? I18n::t("服务器") : I18n::t("本地"))
            .arg(selection.size()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    if (remote) {
        QStringList paths;
        for (const Entry& e : selection)
            paths.append(e.path);
        SshTask task;
        task.kind = SshTask::Remove;
        task.items = paths;
        m_worker->enqueue(task);
    } else {
        for (const Entry& e : selection)
            removeLocalPath(e.path);
        loadLocal(m_localPath);
        appendLog(I18n::t("已删除本地 %1 个项目").arg(selection.size()));
    }
}

void MainWindow::onRefresh()
{
    if (activeView() == m_remoteView) {
        if (m_connected)
            loadRemote(m_remotePath);
    } else {
        loadLocal(m_localPath);
    }
}

void MainWindow::onGoUp()
{
    if (activeView() == m_remoteView) {
        if (m_connected)
            loadRemote(SshSession::parentRemote(m_remotePath));
    } else {
        QDir dir(m_localPath);
        if (dir.cdUp())
            loadLocal(dir.absolutePath());
    }
}

void MainWindow::chooseLocalFolder()
{
    const QString dir = QFileDialog::getExistingDirectory(
        this, I18n::t("选择本地文件夹"), m_localPath,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (!dir.isEmpty())
        loadLocal(dir);
}

FileView* MainWindow::activeView() const
{
    if (m_activeView)
        return m_activeView;
    return m_localView;
}

void MainWindow::showContextMenu(FileView* view, const QPoint& pos)
{
    m_activeView = view;
    QMenu menu(this);

    if (view == m_remoteView) {
        menu.addAction(m_actDownload);
        menu.addSeparator();
        menu.addAction(m_actCut);
        menu.addAction(m_actPaste);
        menu.addSeparator();
        menu.addAction(m_actNewFolder);
        menu.addAction(m_actNewFile);
        menu.addAction(m_actRename);
        menu.addAction(m_actDelete);
        menu.addSeparator();
        menu.addAction(m_actRefresh);
    } else {
        menu.addAction(m_actUpload);
        menu.addSeparator();
        menu.addAction(m_actNewFolder);
        menu.addAction(m_actNewFile);
        menu.addAction(m_actRename);
        menu.addAction(m_actDelete);
        menu.addSeparator();
        menu.addAction(m_actRefresh);
        QAction* browse = menu.addAction(Theme::icon("browse"), I18n::t("浏览文件夹…"));
        connect(browse, &QAction::triggered, this, &MainWindow::chooseLocalFolder);
        QAction* open = menu.addAction(I18n::t("在资源管理器中打开"));
        connect(open, &QAction::triggered, this, [this] {
            QDesktopServices::openUrl(QUrl::fromLocalFile(m_localPath));
        });
    }
    menu.exec(view->viewport()->mapToGlobal(pos));
}

void MainWindow::onOpFailed(const QString& error)
{
    setStatus(I18n::t("操作失败：%1").arg(error));
    appendLog(I18n::t("错误：%1").arg(error));
}

void MainWindow::onOpDone(const QString& summary, bool refreshRemote, bool refreshLocal)
{
    setStatus(summary);
    appendLog(summary);
    if (refreshRemote && m_connected)
        loadRemote(m_remotePath);
    if (refreshLocal)
        loadLocal(m_localPath);
}

void MainWindow::onTransferBegin(const QString& label, qint64 total)
{
    m_progress->setRange(0, 1000);
    m_progress->setValue(total > 0 ? 0 : 0);
    m_progress->setFormat(QStringLiteral("0 B / %1").arg(EntryTableModel::formatSize(total)));
    m_transferLabel->setText(label);
    m_cancelBtn->setEnabled(true);
    appendLog(I18n::t("%1（共 %2）").arg(label, EntryTableModel::formatSize(total)));
}

void MainWindow::onTransferFile(const QString& name)
{
    m_transferLabel->setText(I18n::t("正在传输：%1").arg(name));
}

void MainWindow::onTransferProgress(qint64 done, qint64 total)
{
    const int percent = total > 0 ? int(done * 1000 / total) : 0;
    m_progress->setValue(percent);
    QString text = QStringLiteral("%1 / %2")
                       .arg(EntryTableModel::formatSize(done), EntryTableModel::formatSize(total));
    if (total > 0)
        text += QStringLiteral("  %1%").arg(done * 100 / total);
    m_progress->setFormat(text);
}

void MainWindow::onTransferEnd(bool ok)
{
    m_cancelBtn->setEnabled(false);
    if (ok) {
        m_progress->setValue(1000);
        m_transferLabel->setText(I18n::t("传输完成"));
    } else {
        m_transferLabel->setText(I18n::t("传输被中断"));
    }
}