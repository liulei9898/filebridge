#pragma once

#include <QMainWindow>
#include <QSettings>

#include "entry.h"

class QAction;
class QDockWidget;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QProgressBar;
class QSplitter;
class QSystemTrayIcon;
class QToolButton;

class EntryTableModel;
class FileView;
class SshWorker;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;
    void changeEvent(QEvent* event) override;

private slots:
    void onConnect();
    void onDisconnect();
    void onUpload();
    void onDownload();
    void onNewFolder();
    void onNewFile();
    void onCut();
    void onPaste();
    void onRename();
    void onDelete();
    void onRefresh();
    void onGoUp();
    void chooseLocalFolder();
    void applyTheme(bool dark);
    void switchLanguage(const QString& code);
    void restartApp();

    void onLocalActivated(const Entry& entry);
    void onRemoteActivated(const Entry& entry);
    void onDroppedOnRemote(const QStringList& paths, bool fromRemote, const QString& targetDir);
    void onDroppedOnLocal(const QStringList& remotePaths, const QString& targetDir);

    void onConnected(const QString& home, const QString& fingerprint);
    void onConnectFailed(const QString& error);
    void onDirListed(const QString& path, const QVector<Entry>& entries);
    void onOpFailed(const QString& error);
    void onOpDone(const QString& summary, bool refreshRemote, bool refreshLocal);

    void onTransferBegin(const QString& label, qint64 total);
    void onTransferFile(const QString& name);
    void onTransferProgress(qint64 done, qint64 total);
    void onTransferEnd(bool ok);
    void onLog(const QString& line);

private:
    void buildUi();
    void migrateLegacySettings();
    void buildToolbar();
    void buildTray();
    void refreshIcons();
    void applyDarkTitleBar();
    void hideToTray();
    void restoreFromTray();
    QWidget* buildPanel(bool remote);
    QWidget* buildEmptyState(QWidget* parent);
    void loadLocal(const QString& dir);
    void loadRemote(const QString& dir);
    void updateConnectionState();
    void updateCounts();
    void setStatus(const QString& text);
    void appendLog(const QString& line);
    void showContextMenu(FileView* view, const QPoint& pos);
    void uploadPaths(const QStringList& localPaths, const QString& targetDir = QString());
    void downloadPaths(const QStringList& remotePaths, const QString& targetDir = QString());
    // 拖出到资源管理器前：把远程文件下载到临时目录，返回本地副本路径
    QStringList prepareRemoteDragOut(const QStringList& remotePaths);
    FileView* activeView() const;

    QSettings m_settings;

    SshWorker* m_worker = nullptr;
    EntryTableModel* m_localModel = nullptr;
    EntryTableModel* m_remoteModel = nullptr;
    FileView* m_localView = nullptr;
    FileView* m_remoteView = nullptr;
    FileView* m_activeView = nullptr;
    QLineEdit* m_localPathEdit = nullptr;
    QLineEdit* m_remotePathEdit = nullptr;
    QToolButton* m_localUpBtn = nullptr;
    QToolButton* m_localBrowseBtn = nullptr;
    QToolButton* m_remoteUpBtn = nullptr;
    QToolButton* m_localRefreshBtn = nullptr;
    QToolButton* m_remoteRefreshBtn = nullptr;

    QAction* m_actConnect = nullptr;
    QAction* m_actDisconnect = nullptr;
    QAction* m_actUpload = nullptr;
    QAction* m_actDownload = nullptr;
    QAction* m_actNewFolder = nullptr;
    QAction* m_actNewFile = nullptr;
    QAction* m_actCut = nullptr;
    QAction* m_actPaste = nullptr;
    QAction* m_actRename = nullptr;
    QAction* m_actDelete = nullptr;
    QAction* m_actRefresh = nullptr;
    QAction* m_actUp = nullptr;
    QAction* m_actLog = nullptr;
    QAction* m_actTheme = nullptr;
    QAction* m_actLanguage = nullptr;
    QLabel* m_emptyIcon = nullptr;

    QLabel* m_transferLabel = nullptr;
    QProgressBar* m_progress = nullptr;
    QToolButton* m_cancelBtn = nullptr;
    QLabel* m_statusLabel = nullptr;
    QLabel* m_countLabel = nullptr;
    QLabel* m_remoteBadge = nullptr;
    class QStackedWidget* m_remoteStack = nullptr;
    QPlainTextEdit* m_log = nullptr;
    QDockWidget* m_logDock = nullptr;
    QSystemTrayIcon* m_tray = nullptr;
    bool m_trayHintShown = false;

    QString m_localPath;
    QString m_remotePath;
    QStringList m_remoteClipboard; // 剪切（待移动）的远程路径
    bool m_connected = false;
    bool m_connecting = false;
};