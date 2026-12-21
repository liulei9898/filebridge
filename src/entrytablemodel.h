#pragma once

#include <QAbstractTableModel>
#include <QIcon>

#include "entry.h"

// 本地 / 远程目录列表共用的表格模型
class EntryTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum Column { NameColumn = 0, SizeColumn, TimeColumn, PermsColumn, ColumnCount };

    explicit EntryTableModel(bool remote, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    void sort(int column, Qt::SortOrder order = Qt::AscendingOrder) override;

    void setEntries(const QVector<Entry>& entries);
    void refreshIcons(); // 切换皮肤后刷新图标
    const QVector<Entry>& entries() const { return m_entries; }
    const Entry& entryAt(int row) const;
    int rowOfPath(const QString& path) const;

    static QString formatSize(qint64 bytes);

private:
    QVector<Entry> m_entries;
    bool m_remote = false;
    QIcon m_dirIcon;
    QIcon m_fileIcon;
};