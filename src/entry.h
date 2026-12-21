#pragma once

#include <QDateTime>
#include <QMetaType>
#include <QString>
#include <QVector>

// 本地或远程的一个目录项
struct Entry {
    QString name;
    QString path;        // 完整路径
    qint64 size = 0;     // 字节
    QDateTime modified;
    bool isDir = false;
    bool isParent = false; // 表示上级目录 ".."
    QString perms;         // 远程权限描述，如 drwxr-xr-x
};

Q_DECLARE_METATYPE(Entry)
Q_DECLARE_METATYPE(QVector<Entry>)