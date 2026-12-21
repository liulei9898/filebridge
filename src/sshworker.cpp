#include "sshworker.h"

#include <QDir>
#include <QFileInfo>

#include <functional>

#include "entrytablemodel.h"

SshWorker::SshWorker(QObject* parent)
    : QThread(parent)
{
}

SshWorker::~SshWorker()
{
    shutdown();
    wait(5000);
}

void SshWorker::enqueue(const SshTask& task)
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_queue.push_back(task);
    }
    m_cv.notify_one();
}

void SshWorker::requestCancel()
{
    m_cancel = true;
}

void SshWorker::shutdown()
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_stopping = true;
    }
    m_cancel = true;
    m_cv.notify_all();
}

void SshWorker::run()
{
    for (;;) {
        SshTask task;
        {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_cv.wait(lock, [this] { return m_stopping || !m_queue.empty(); });
            if (m_stopping)
                break;
            task = m_queue.front();
            m_queue.pop_front();
        }

        m_cancel = false;
        emit busyChanged(true);
        try {
            handle(task);
        } catch (const TransferCancelled&) {
            emit transferEnd(false);
            emit logLine(QStringLiteral("操作已取消"));
            emit opDone(QStringLiteral("已取消"), true, true);
        } catch (const std::exception& e) {
            emit transferEnd(false);
            emit opFailed(QString::fromUtf8(e.what()));
        }
        emit busyChanged(false);
    }
    m_session.disconnect();
}

void SshWorker::handle(const SshTask& task)
{
    switch (task.kind) {
    case SshTask::Connect:
        doConnect(task);
        break;
    case SshTask::List:
        doList(task);
        break;
    case SshTask::Upload:
        doUpload(task);
        break;
    case SshTask::Download:
        doDownload(task);
        break;
    case SshTask::Mkdir:
        doMkdir(task);
        break;
    case SshTask::NewFile:
        doNewFile(task);
        break;
    case SshTask::Remove:
        doRemove(task);
        break;
    case SshTask::Rename:
        doRename(task);
        break;
    case SshTask::Move:
        doMove(task);
        break;
    case SshTask::Disconnect:
        m_session.disconnect();
        emit logLine(QStringLiteral("已断开连接"));
        break;
    }
}

void SshWorker::doConnect(const SshTask& task)
{
    emit logLine(QStringLiteral("正在连接 %1:%2 ...").arg(task.host).arg(task.port));
    try {
        m_session.connectToServer(task.host, task.port, task.user, task.password);
        emit logLine(QStringLiteral("登录成功，主机指纹 %1").arg(m_session.fingerprint()));
        emit connected(m_session.home(), m_session.fingerprint());
    } catch (const std::exception& e) {
        emit connectFailed(QString::fromUtf8(e.what()));
    }
}

void SshWorker::doList(const SshTask& task)
{
    emit dirListed(task.path, m_session.list(task.path));
}

namespace {

struct UploadItem {
    QString local;
    QString remote;
    qint64 size = 0;
    bool dir = false;
};

struct DownloadItem {
    QString remote;
    QString local;
    qint64 size = 0;
    bool dir = false;
};

} // namespace

void SshWorker::doUpload(const SshTask& task)
{
    emit logLine(QStringLiteral("准备上传 %1 个项目").arg(task.items.size()));

    QVector<UploadItem> plan;
    qint64 totalBytes = 0;
    int fileCount = 0;

    std::function<void(const QString&, const QString&)> walk =
        [&](const QString& localPath, const QString& remotePath) {
            QFileInfo info(localPath);
            if (info.isDir()) {
                plan.append(UploadItem { localPath, remotePath, 0, true });
                const QFileInfoList children = QDir(localPath).entryInfoList(
                    QDir::NoDotAndDotDot | QDir::AllEntries | QDir::Hidden | QDir::System);
                for (const QFileInfo& child : children)
                    walk(child.absoluteFilePath(), SshSession::joinRemote(remotePath, child.fileName()));
            } else {
                plan.append(UploadItem { localPath, remotePath, info.size(), false });
                totalBytes += info.size();
                ++fileCount;
            }
        };

    for (const QString& item : task.items) {
        QFileInfo info(item);
        const QString remoteTarget = SshSession::joinRemote(task.remoteDir, info.fileName());
        walk(info.absoluteFilePath(), remoteTarget);
    }

    emit transferBegin(QStringLiteral("上传 %1 个文件").arg(fileCount), totalBytes);

    qint64 baseDone = 0;
    for (const UploadItem& item : plan) {
        if (m_cancel)
            throw TransferCancelled();
        if (item.dir) {
            m_session.makeDirs(item.remote);
            continue;
        }
        const QString fileName = QFileInfo(item.local).fileName();
        emit transferFile(fileName);
        const qint64 base = baseDone;
        bool hinted = false;
        m_session.uploadFile(item.local, item.remote, [this, base, totalBytes, &hinted, fileName, &item](qint64 done, qint64) {
            if (!hinted && done > 0) {
                hinted = true;
                emit transferFile(fileName + (done >= item.size ? QStringLiteral("（已存在，跳过）")
                                                                : QStringLiteral("（断点续传）")));
            }
            emit transferProgress(base + done, totalBytes);
            return !m_cancel.load();
        }, task.forceOverwrite);
        baseDone += item.size;
        emit transferProgress(baseDone, totalBytes);
        emit logLine(QStringLiteral("已上传 %1").arg(item.remote));
    }

    emit transferEnd(true);
    emit opDone(QStringLiteral("上传完成：%1 个文件，共 %2")
                    .arg(fileCount)
                    .arg(EntryTableModel::formatSize(totalBytes)),
                true, false);
}

void SshWorker::doDownload(const SshTask& task)
{
    emit logLine(QStringLiteral("准备下载 %1 个项目").arg(task.items.size()));

    QVector<DownloadItem> plan;
    qint64 totalBytes = 0;
    int fileCount = 0;

    std::function<void(const QString&, const QString&)> walk =
        [&](const QString& remotePath, const QString& localPath) {
            qint64 size = 0;
            bool isDir = false;
            if (!m_session.statPath(remotePath, &size, &isDir))
                return;
            if (isDir) {
                plan.append(DownloadItem { remotePath, localPath, 0, true });
                for (const Entry& child : m_session.list(remotePath))
                    walk(child.path, QDir(localPath).filePath(child.name));
            } else {
                plan.append(DownloadItem { remotePath, localPath, size, false });
                totalBytes += size;
                ++fileCount;
            }
        };

    for (const QString& item : task.items) {
        const QString name = item.section('/', -1);
        walk(item, QDir(task.localDir).filePath(name));
    }

    emit transferBegin(QStringLiteral("下载 %1 个文件").arg(fileCount), totalBytes);

    qint64 baseDone = 0;
    for (const DownloadItem& item : plan) {
        if (m_cancel)
            throw TransferCancelled();
        if (item.dir) {
            QDir().mkpath(item.local);
            continue;
        }
        const QString remoteName = item.remote.section('/', -1);
        emit transferFile(remoteName);
        const qint64 base = baseDone;
        bool hinted = false;
        m_session.downloadFile(item.remote, item.local, [this, base, totalBytes, &hinted, remoteName, &item](qint64 done, qint64) {
            if (!hinted && done > 0) {
                hinted = true;
                emit transferFile(remoteName + (done >= item.size ? QStringLiteral("（已存在，跳过）")
                                                                  : QStringLiteral("（断点续传）")));
            }
            emit transferProgress(base + done, totalBytes);
            return !m_cancel.load();
        }, task.forceOverwrite);
        baseDone += item.size;
        emit transferProgress(baseDone, totalBytes);
        emit logLine(QStringLiteral("已下载 %1").arg(item.local));
    }

    emit transferEnd(true);
    emit opDone(QStringLiteral("下载完成：%1 个文件").arg(fileCount), true, true);
}

void SshWorker::doMkdir(const SshTask& task)
{
    m_session.makeDirs(task.path);
    emit logLine(QStringLiteral("已创建目录 %1").arg(task.path));
    emit opDone(QStringLiteral("已创建目录"), true, false);
}

void SshWorker::doNewFile(const SshTask& task)
{
    m_session.createFile(task.path);
    emit logLine(QStringLiteral("已创建文件 %1").arg(task.path));
    emit opDone(QStringLiteral("已创建文件"), true, false);
}

void SshWorker::doRemove(const SshTask& task)
{
    for (const QString& item : task.items) {
        m_session.removeRecursive(item);
        emit logLine(QStringLiteral("已删除 %1").arg(item));
    }
    emit opDone(QStringLiteral("删除完成"), true, false);
}

void SshWorker::doRename(const SshTask& task)
{
    m_session.renamePath(task.path, task.path2);
    emit logLine(QStringLiteral("已重命名 %1").arg(task.path2));
    emit opDone(QStringLiteral("重命名完成"), true, false);
}

void SshWorker::doMove(const SshTask& task)
{
    int moved = 0;
    for (const QString& item : task.items) {
        const QString target = SshSession::joinRemote(task.remoteDir, item.section('/', -1));
        if (target == item)
            continue; // 已在目标目录
        m_session.renamePath(item, target);
        emit logLine(QStringLiteral("已移动 %1 → %2").arg(item, target));
        ++moved;
    }
    emit opDone(moved > 0 ? QStringLiteral("已移动 %1 个项目").arg(moved) : QStringLiteral("目标位置相同，未移动"),
                true, false);
}