#pragma once

#include <QString>
#include <QStringList>
#include <QThread>
#include <QVector>

#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>

#include "entry.h"
#include "sftpsession.h"

// 交给工作线程执行的任务
struct SshTask {
    enum Kind { Connect, List, Upload, Download, Mkdir, NewFile, Remove, Rename, Move, Disconnect };

    Kind kind = List;
    QString host;
    int port = 22;
    QString user;
    QString password;
    QString path;   // List / Mkdir / Rename(源)
    QString path2;  // Rename(目标)
    QString remoteDir;
    QString localDir;
    QStringList items;
    bool forceOverwrite = false; // 强制覆盖（忽略续传/跳过判断）
};

// 单线程执行所有 SFTP 操作，避免阻塞界面
class SshWorker : public QThread {
    Q_OBJECT
public:
    explicit SshWorker(QObject* parent = nullptr);
    ~SshWorker() override;

    void enqueue(const SshTask& task);
    void requestCancel();
    void shutdown();

signals:
    void connected(const QString& home, const QString& fingerprint);
    void connectFailed(const QString& error);
    void dirListed(const QString& path, const QVector<Entry>& entries);
    void opFailed(const QString& message);
    void opDone(const QString& summary, bool refreshRemote, bool refreshLocal);
    void transferBegin(const QString& label, qint64 totalBytes);
    void transferFile(const QString& name);
    void transferProgress(qint64 done, qint64 total);
    void transferEnd(bool ok);
    void logLine(const QString& text);
    void busyChanged(bool busy);

protected:
    void run() override;

private:
    void handle(const SshTask& task);
    void doConnect(const SshTask& task);
    void doList(const SshTask& task);
    void doUpload(const SshTask& task);
    void doDownload(const SshTask& task);
    void doMkdir(const SshTask& task);
    void doNewFile(const SshTask& task);
    void doRemove(const SshTask& task);
    void doRename(const SshTask& task);
    void doMove(const SshTask& task);

    SshSession m_session;

    std::mutex m_mutex;
    std::condition_variable m_cv;
    std::deque<SshTask> m_queue;
    bool m_stopping = false;
    std::atomic<bool> m_cancel { false };
};