#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>

#include <libssh2.h>
#include <libssh2_sftp.h>

#include <QByteArray>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStringList>

#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>

#include "sftpsession.h"

namespace {

constexpr int kMaxConnectTimeoutMs = 15000;
constexpr size_t kChunkSize = 256 * 1024;

void ensureRuntime()
{
    static std::once_flag flag;
    std::call_once(flag, [] {
        WSADATA data;
        WSAStartup(MAKEWORD(2, 2), &data);
        libssh2_init(0);
    });
}

std::string toStd(const QString& s)
{
    return std::string(s.toUtf8().constData());
}

// 交互式认证（部分服务器禁用 password 认证）
void kbdInteractiveCallback(const char*, int, const char*, int,
                            int numPrompts,
                            const LIBSSH2_USERAUTH_KBDINT_PROMPT*,
                            LIBSSH2_USERAUTH_KBDINT_RESPONSE* responses,
                            void** abstract)
{
    auto* pass = static_cast<QByteArray*>(*abstract);
    if (!pass)
        return;
    for (int i = 0; i < numPrompts; ++i) {
        responses[i].text = static_cast<char*>(std::malloc(pass->size()));
        std::memcpy(responses[i].text, pass->constData(), size_t(pass->size()));
        responses[i].length = unsigned(pass->size());
    }
}

QString permsFromLongEntry(const QByteArray& longEntry, unsigned long mode)
{
    if (longEntry.size() >= 10)
        return QString::fromLatin1(longEntry.left(10));

    // 无长格式时根据 mode 拼一个简化权限串
    QString s;
    s += (mode & LIBSSH2_SFTP_S_IFDIR) ? 'd' : ((mode & LIBSSH2_SFTP_S_IFLNK) ? 'l' : '-');
    s += (mode & LIBSSH2_SFTP_S_IRUSR) ? 'r' : '-';
    s += (mode & LIBSSH2_SFTP_S_IWUSR) ? 'w' : '-';
    s += (mode & LIBSSH2_SFTP_S_IXUSR) ? 'x' : '-';
    s += (mode & LIBSSH2_SFTP_S_IRGRP) ? 'r' : '-';
    s += (mode & LIBSSH2_SFTP_S_IWGRP) ? 'w' : '-';
    s += (mode & LIBSSH2_SFTP_S_IXGRP) ? 'x' : '-';
    s += (mode & LIBSSH2_SFTP_S_IROTH) ? 'r' : '-';
    s += (mode & LIBSSH2_SFTP_S_IWOTH) ? 'w' : '-';
    s += (mode & LIBSSH2_SFTP_S_IXOTH) ? 'x' : '-';
    return s;
}

} // namespace

SshSession::SshSession() = default;

SshSession::~SshSession()
{
    disconnect();
}

void SshSession::closeHandles()
{
    auto* session = static_cast<LIBSSH2_SESSION*>(m_session);
    if (m_sftp) {
        libssh2_sftp_shutdown(static_cast<LIBSSH2_SFTP*>(m_sftp));
        m_sftp = nullptr;
    }
    if (session) {
        libssh2_session_disconnect(session, "bye");
        libssh2_session_free(session);
        m_session = nullptr;
    }
    if (m_sock) {
        closesocket(SOCKET(m_sock));
        m_sock = 0;
    }
}

void SshSession::disconnect()
{
    closeHandles();
    m_fingerprint.clear();
    m_home = "/";
}

void SshSession::fail(const QString& what) const
{
    QString detail;
    if (m_session) {
        char* msg = nullptr;
        int len = 0;
        libssh2_session_last_error(static_cast<LIBSSH2_SESSION*>(m_session), &msg, &len, 0);
        if (msg && len > 0)
            detail = QString::fromUtf8(msg, len);
    }
    QString text = detail.isEmpty() ? what : QString("%1：%2").arg(what, detail);
    throw std::runtime_error(toStd(text));
}

void SshSession::connectToServer(const QString& host, int port, const QString& user, const QString& password)
{
    disconnect();
    ensureRuntime();

    QByteArray hostUtf8 = host.toUtf8();
    QByteArray portStr = QByteArray::number(port);

    addrinfo hints {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    addrinfo* result = nullptr;
    if (getaddrinfo(hostUtf8.constData(), portStr.constData(), &hints, &result) != 0)
        throw std::runtime_error(toStd(QString("无法解析主机名：%1").arg(host)));

    SOCKET sock = INVALID_SOCKET;
    for (addrinfo* p = result; p; p = p->ai_next) {
        sock = ::socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sock == INVALID_SOCKET)
            continue;
        u_long nonBlocking = 1;
        ioctlsocket(sock, FIONBIO, &nonBlocking);

        bool connected = false;
        if (::connect(sock, p->ai_addr, int(p->ai_addrlen)) == 0) {
            connected = true;
        } else if (WSAGetLastError() == WSAEWOULDBLOCK) {
            fd_set writeSet;
            FD_ZERO(&writeSet);
            FD_SET(sock, &writeSet);
            timeval tv { kMaxConnectTimeoutMs / 1000, 0 };
            if (select(0, nullptr, &writeSet, nullptr, &tv) > 0) {
                int err = 0;
                int len = sizeof(err);
                getsockopt(sock, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&err), &len);
                connected = (err == 0);
            }
        }
        nonBlocking = 0;
        ioctlsocket(sock, FIONBIO, &nonBlocking);

        if (connected)
            break;
        ::closesocket(sock);
        sock = INVALID_SOCKET;
    }
    freeaddrinfo(result);

    if (sock == INVALID_SOCKET)
        throw std::runtime_error(toStd(QString("无法连接 %1:%2，请检查网络 / 防火墙 / 端口").arg(host).arg(port)));

    m_sock = quintptr(sock);

    LIBSSH2_SESSION* session = libssh2_session_init();
    if (!session) {
        closeHandles();
        throw std::runtime_error("初始化 SSH 会话失败（内存不足）");
    }
    m_session = session;
    libssh2_session_set_blocking(session, 1);
    libssh2_session_set_timeout(session, 60000);

    if (libssh2_session_handshake(session, sock) != 0) {
        QString detail = "SSH 握手失败";
        char* msg = nullptr;
        int len = 0;
        libssh2_session_last_error(session, &msg, &len, 0);
        closeHandles();
        throw std::runtime_error(toStd(len > 0 ? QString("%1：%2").arg(detail, QString::fromUtf8(msg, len)) : detail));
    }

    // 主机指纹（SHA256，与本机记录比对，防止中间人替换服务器）
    const char* hash = libssh2_hostkey_hash(session, LIBSSH2_HOSTKEY_HASH_SHA256);
    if (hash)
        m_fingerprint = "SHA256:" + QString::fromLatin1(QByteArray(hash, 32).toBase64());

    QByteArray userUtf8 = user.toUtf8();
    QByteArray passUtf8 = password.toUtf8();

    int rc = libssh2_userauth_password(session, userUtf8.constData(), passUtf8.constData());
    if (rc != 0) {
        // 再尝试键盘交互认证
        *libssh2_session_abstract(session) = &passUtf8;
        rc = libssh2_userauth_keyboard_interactive(session, userUtf8.constData(), &kbdInteractiveCallback);
    }
    if (rc != 0) {
        libssh2_userauth_list(session, userUtf8.constData(), unsigned(userUtf8.size()));
        closeHandles();
        throw std::runtime_error("登录失败：用户名或密码错误（也可能是服务器禁止密码登录）");
    }

    m_sftp = libssh2_sftp_init(session);
    if (!m_sftp) {
        closeHandles();
        throw std::runtime_error("SFTP 子系统初始化失败，请确认服务器已启用 sftp-server");
    }

    char pathBuf[4096];
    int n = libssh2_sftp_realpath(static_cast<LIBSSH2_SFTP*>(m_sftp), ".", pathBuf, sizeof(pathBuf) - 1);
    if (n > 0) {
        pathBuf[n] = '\0';
        m_home = QString::fromUtf8(pathBuf, n);
    } else {
        m_home = "/";
    }
}

QString SshSession::joinRemote(const QString& dir, const QString& name)
{
    if (dir.isEmpty())
        return name;
    if (dir.endsWith('/'))
        return dir + name;
    return dir + "/" + name;
}

QString SshSession::parentRemote(const QString& path)
{
    if (path.isEmpty() || path == "/")
        return "/";
    QString p = path;
    while (p.size() > 1 && p.endsWith('/'))
        p.chop(1);
    int idx = p.lastIndexOf('/');
    if (idx <= 0)
        return "/";
    return p.left(idx);
}

QVector<Entry> SshSession::list(const QString& path)
{
    if (!m_sftp)
        throw std::runtime_error("尚未连接服务器");

    QVector<Entry> entries;
    QByteArray pathUtf8 = path.toUtf8();
    LIBSSH2_SFTP_HANDLE* handle = libssh2_sftp_opendir(static_cast<LIBSSH2_SFTP*>(m_sftp), pathUtf8.constData());
    if (!handle)
        fail(QString("无法打开目录 %1").arg(path));

    char nameBuf[1024];
    char longBuf[1024];
    LIBSSH2_SFTP_ATTRIBUTES attrs {};

    for (;;) {
        int n = libssh2_sftp_readdir_ex(handle, nameBuf, sizeof(nameBuf) - 1, longBuf, sizeof(longBuf) - 1, &attrs);
        if (n == 0)
            break;
        if (n < 0) {
            libssh2_sftp_closedir(handle);
            fail(QString("读取目录 %1 失败").arg(path));
        }
        nameBuf[n] = '\0';
        longBuf[sizeof(longBuf) - 1] = '\0';

        QString name = QString::fromUtf8(nameBuf, n);
        if (name == "." || name == "..")
            continue;

        Entry e;
        e.name = name;
        e.path = joinRemote(path, name);
        e.size = qint64(attrs.filesize);
        e.modified = QDateTime::fromSecsSinceEpoch(qint64(attrs.mtime));
        e.perms = permsFromLongEntry(QByteArray(longBuf), attrs.permissions);
        e.isDir = LIBSSH2_SFTP_S_ISDIR(attrs.permissions);

        // 符号链接：跟随到目标判断真实类型
        if (LIBSSH2_SFTP_S_ISLNK(attrs.permissions)) {
            LIBSSH2_SFTP_ATTRIBUTES target {};
            QByteArray targetUtf8 = e.path.toUtf8();
            if (libssh2_sftp_stat(static_cast<LIBSSH2_SFTP*>(m_sftp), targetUtf8.constData(), &target) == 0) {
                e.isDir = LIBSSH2_SFTP_S_ISDIR(target.permissions);
                e.size = qint64(target.filesize);
            }
            e.perms = "l" + e.perms.mid(1);
        }
        entries.append(e);
    }
    libssh2_sftp_closedir(handle);
    return entries;
}

bool SshSession::statPath(const QString& path, qint64* size, bool* isDir, qint64* mtime)
{
    LIBSSH2_SFTP_ATTRIBUTES attrs {};
    QByteArray p = path.toUtf8();
    if (libssh2_sftp_stat(static_cast<LIBSSH2_SFTP*>(m_sftp), p.constData(), &attrs) != 0)
        return false;
    if (size)
        *size = qint64(attrs.filesize);
    if (isDir)
        *isDir = LIBSSH2_SFTP_S_ISDIR(attrs.permissions);
    if (mtime)
        *mtime = qint64(attrs.mtime);
    return true;
}

void SshSession::makeDirs(const QString& path)
{
    if (path.isEmpty() || path == "/")
        return;
    QStringList parts = path.split('/', Qt::SkipEmptyParts);
    QString current = path.startsWith('/') ? QString() : QString(".");
    for (const QString& part : parts) {
        current = current.isEmpty() ? ("/" + part) : (current + "/" + part);
        QByteArray p = current.toUtf8();
        if (libssh2_sftp_mkdir(static_cast<LIBSSH2_SFTP*>(m_sftp), p.constData(), 0755) != 0) {
            unsigned long sftpErr = libssh2_sftp_last_error(static_cast<LIBSSH2_SFTP*>(m_sftp));
            if (sftpErr == LIBSSH2_FX_NO_SUCH_FILE || sftpErr == LIBSSH2_FX_FILE_ALREADY_EXISTS ||
                sftpErr == LIBSSH2_FX_FAILURE || sftpErr == LIBSSH2_FX_PERMISSION_DENIED) {
                continue; // 已存在则跳过
            }
            fail(QString("创建远程目录 %1 失败").arg(current));
        }
    }
}

void SshSession::createFile(const QString& path)
{
    QByteArray p = path.toUtf8();
    LIBSSH2_SFTP_HANDLE* handle = libssh2_sftp_open(static_cast<LIBSSH2_SFTP*>(m_sftp), p.constData(),
                                                    LIBSSH2_FXF_WRITE | LIBSSH2_FXF_CREAT | LIBSSH2_FXF_EXCL, 0644);
    if (!handle) {
        unsigned long sftpErr = libssh2_sftp_last_error(static_cast<LIBSSH2_SFTP*>(m_sftp));
        if (sftpErr == LIBSSH2_FX_FILE_ALREADY_EXISTS)
            throw std::runtime_error(toStd(QString("文件已存在：%1").arg(path)));
        fail(QString("创建文件 %1 失败").arg(path));
    }
    libssh2_sftp_close(handle);
}

void SshSession::removeRecursive(const QString& path)
{
    qint64 size = 0;
    bool isDir = false;
    if (!statPath(path, &size, &isDir))
        return; // 已不存在

    if (!isDir) {
        QByteArray p = path.toUtf8();
        if (libssh2_sftp_unlink(static_cast<LIBSSH2_SFTP*>(m_sftp), p.constData()) != 0)
            fail(QString("删除文件 %1 失败").arg(path));
        return;
    }

    for (const Entry& child : list(path))
        removeRecursive(child.path);

    QByteArray p = path.toUtf8();
    if (libssh2_sftp_rmdir(static_cast<LIBSSH2_SFTP*>(m_sftp), p.constData()) != 0)
        fail(QString("删除目录 %1 失败").arg(path));
}

void SshSession::renamePath(const QString& from, const QString& to)
{
    QByteArray a = from.toUtf8();
    QByteArray b = to.toUtf8();
    if (libssh2_sftp_rename(static_cast<LIBSSH2_SFTP*>(m_sftp), a.constData(), b.constData()) != 0)
        fail(QString("重命名 %1 失败").arg(from));
}

void SshSession::downloadFile(const QString& remote, const QString& local, const ProgressFn& progress,
                              bool forceOverwrite)
{
    qint64 total = 0;
    qint64 remoteMtime = 0;
    bool isDir = false;
    statPath(remote, &total, &isDir, &remoteMtime);

    QDir().mkpath(QFileInfo(local).absolutePath());

    // 断点续传：本地已存在同名文件时，从已下载的字节处继续
    QFile file(local);
    qint64 startAt = 0;
    if (!forceOverwrite && file.exists() && total > 0) {
        const qint64 localSize = file.size();
        const qint64 localMtime = QFileInfo(local).lastModified().toSecsSinceEpoch();
        // 大小一致且本地不早于远端，视为已下载完成
        if (localSize == total && localMtime + 2 >= remoteMtime) {
            if (progress)
                progress(total, total);
            return;
        }
        if (localSize < total)
            startAt = localSize;
    }

    QByteArray remoteUtf8 = remote.toUtf8();
    LIBSSH2_SFTP_HANDLE* handle = libssh2_sftp_open(static_cast<LIBSSH2_SFTP*>(m_sftp), remoteUtf8.constData(),
                                                    LIBSSH2_FXF_READ, 0);
    if (!handle)
        fail(QString("无法打开远程文件 %1").arg(remote));

    const QIODevice::OpenMode mode = startAt > 0 ? (QIODevice::WriteOnly | QIODevice::Append)
                                                 : QIODevice::WriteOnly;
    if (!file.open(mode)) {
        libssh2_sftp_close(handle);
        throw std::runtime_error(toStd(QString("无法写入本地文件 %1").arg(local)));
    }

    qint64 done = startAt;
    if (startAt > 0) {
        libssh2_sftp_seek64(handle, libssh2_uint64_t(startAt));
        if (progress && !progress(done, total)) {
            libssh2_sftp_close(handle);
            file.close();
            throw TransferCancelled();
        }
    }

    QByteArray buffer(int(kChunkSize), Qt::Uninitialized);
    for (;;) {
        ssize_t n = libssh2_sftp_read(handle, buffer.data(), size_t(buffer.size()));
        if (n == 0)
            break;
        if (n < 0) {
            libssh2_sftp_close(handle);
            file.close(); // 保留已下载部分，下次可续传
            fail(QString("读取远程文件 %1 失败").arg(remote));
        }
        file.write(buffer.constData(), n);
        done += n;
        if (progress && !progress(done, total)) {
            libssh2_sftp_close(handle);
            file.close();
            throw TransferCancelled();
        }
    }
    libssh2_sftp_close(handle);
    file.close();
}

void SshSession::uploadFile(const QString& local, const QString& remote, const ProgressFn& progress,
                            bool forceOverwrite)
{
    QFile file(local);
    if (!file.open(QIODevice::ReadOnly))
        throw std::runtime_error(toStd(QString("无法读取本地文件 %1").arg(local)));

    const qint64 total = file.size();
    const qint64 localMtime = QFileInfo(local).lastModified().toSecsSinceEpoch();

    // 断点续传：远端已存在同名文件时，从已上传的字节处继续
    qint64 startAt = 0;
    qint64 remoteSize = 0;
    qint64 remoteMtime = 0;
    bool remoteIsDir = false;
    if (!forceOverwrite && statPath(remote, &remoteSize, &remoteIsDir, &remoteMtime) && !remoteIsDir) {
        // 大小一致且远端不早于本地源文件，视为已上传完成
        if (remoteSize == total && remoteMtime + 2 >= localMtime) {
            if (progress)
                progress(total, total);
            file.close();
            return;
        }
        if (remoteSize < total)
            startAt = remoteSize;
    }

    QByteArray remoteUtf8 = remote.toUtf8();
    unsigned long flags = LIBSSH2_FXF_WRITE | LIBSSH2_FXF_CREAT;
    if (startAt == 0)
        flags |= LIBSSH2_FXF_TRUNC;
    LIBSSH2_SFTP_HANDLE* handle = libssh2_sftp_open(static_cast<LIBSSH2_SFTP*>(m_sftp), remoteUtf8.constData(),
                                                    flags, 0644);
    if (!handle) {
        file.close();
        fail(QString("无法创建远程文件 %1").arg(remote));
    }

    qint64 done = startAt;
    if (startAt > 0) {
        file.seek(startAt);
        libssh2_sftp_seek64(handle, libssh2_uint64_t(startAt));
        if (progress && !progress(done, total)) {
            libssh2_sftp_close(handle);
            file.close();
            throw TransferCancelled();
        }
    }

    QByteArray buffer(int(kChunkSize), Qt::Uninitialized);
    for (;;) {
        qint64 read = file.read(buffer.data(), buffer.size());
        if (read < 0) {
            libssh2_sftp_close(handle);
            file.close();
            throw std::runtime_error(toStd(QString("读取本地文件失败：%1").arg(local)));
        }
        if (read == 0)
            break;

        qint64 offset = 0;
        while (offset < read) {
            ssize_t written = libssh2_sftp_write(handle, buffer.constData() + offset, size_t(read - offset));
            if (written < 0) {
                libssh2_sftp_close(handle);
                file.close();
                fail(QString("写入远程文件 %1 失败").arg(remote));
            }
            offset += written;
            done += written;
            if (progress && !progress(done, total)) {
                libssh2_sftp_close(handle);
                file.close();
                throw TransferCancelled();
            }
        }
    }
    libssh2_sftp_close(handle);
    file.close();
}