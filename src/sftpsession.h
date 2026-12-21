#pragma once

#include <QString>
#include <QVector>
#include <functional>
#include <stdexcept>

#include "entry.h"

// 用户主动取消传输时抛出
struct TransferCancelled : std::runtime_error {
    TransferCancelled() : std::runtime_error("传输已取消") {}
};

// 基于 libssh2 的同步 SFTP 会话（只在工作线程内使用）
class SshSession {
public:
    // 返回 false 表示取消当前传输
    using ProgressFn = std::function<bool(qint64 done, qint64 total)>;

    SshSession();
    ~SshSession();

    void connectToServer(const QString& host, int port, const QString& user, const QString& password);
    void disconnect();
    bool isConnected() const { return m_sftp != nullptr; }

    QString home() const { return m_home; }
    QString fingerprint() const { return m_fingerprint; }

    QVector<Entry> list(const QString& path);
    bool statPath(const QString& path, qint64* size, bool* isDir, qint64* mtime = nullptr);
    void makeDirs(const QString& path);
    void createFile(const QString& path);
    void removeRecursive(const QString& path);
    void renamePath(const QString& from, const QString& to);

    void downloadFile(const QString& remote, const QString& local, const ProgressFn& progress,
                      bool forceOverwrite = false);
    void uploadFile(const QString& local, const QString& remote, const ProgressFn& progress,
                    bool forceOverwrite = false);

    static QString joinRemote(const QString& dir, const QString& name);
    static QString parentRemote(const QString& path);

private:
    [[noreturn]] void fail(const QString& what) const;
    void closeHandles();

    quintptr m_sock = 0;
    void* m_session = nullptr;
    void* m_sftp = nullptr;
    QString m_home = "/";
    QString m_fingerprint;
};