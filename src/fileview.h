#pragma once

#include <QStringList>
#include <QTableView>

#include <functional>

#include "entry.h"

// 拖拽时携带远程路径的自定义 MIME 类型
extern const char* const kRemoteMimeType;

// 本地 / 远程文件列表视图，负责拖拽的发起与接收
class FileView : public QTableView {
    Q_OBJECT
public:
    explicit FileView(bool remote, QWidget* parent = nullptr);

    bool isRemoteView() const { return m_remote; }
    QVector<Entry> selectedEntries() const;
    void setModel(QAbstractItemModel* model) override;

    // 远程文件拖出到资源管理器时，用于生成本地临时副本（返回本地路径列表）
    void setDragOutProvider(std::function<QStringList(const QStringList&)> provider)
    {
        m_dragOutProvider = std::move(provider);
    }

signals:
    void entryActivated(const Entry& entry);
    // 拖入远程面板（fromRemote=true 表示远程内部移动）；targetDir 为空表示当前目录
    void droppedOnRemote(const QStringList& paths, bool fromRemote, const QString& targetDir);
    // 拖入本地面板（远程文件下载到本地）
    void droppedOnLocal(const QStringList& remotePaths, const QString& targetDir);

protected:
    void startDrag(Qt::DropActions supportedActions) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragMoveEvent(QDragMoveEvent* event) override;
    void dragLeaveEvent(QDragLeaveEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    void setDropHighlight(bool on);

    bool m_remote = false;
    std::function<QStringList(const QStringList&)> m_dragOutProvider;
};