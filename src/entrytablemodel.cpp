#include "theme.h"
#include "entrytablemodel.h"

#include <QApplication>
#include <QColor>
#include <QStyle>
#include <algorithm>

EntryTableModel::EntryTableModel(bool remote, QObject* parent)
    : QAbstractTableModel(parent), m_remote(remote)
{
    m_dirIcon = Theme::icon("folder");
    m_fileIcon = Theme::icon("file");
}

void EntryTableModel::refreshIcons()
{
    m_dirIcon = Theme::icon("folder");
    m_fileIcon = Theme::icon("file");
    if (!m_entries.isEmpty())
        emit dataChanged(index(0, NameColumn), index(m_entries.size() - 1, NameColumn),
                         { Qt::DecorationRole });
}

int EntryTableModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

int EntryTableModel::columnCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QString EntryTableModel::formatSize(qint64 bytes)
{
    if (bytes < 1024)
        return QString("%1 B").arg(bytes);
    static const char* units[] = { "KB", "MB", "GB", "TB" };
    double v = bytes / 1024.0;
    int i = 0;
    while (v >= 1024.0 && i < 3) {
        v /= 1024.0;
        ++i;
    }
    return QString::number(v, 'f', v >= 100 ? 0 : 1) + " " + units[i];
}

const Entry& EntryTableModel::entryAt(int row) const
{
    return m_entries.at(row);
}

int EntryTableModel::rowOfPath(const QString& path) const
{
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).path == path)
            return i;
    }
    return -1;
}

QVariant EntryTableModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return QVariant();

    const Entry& e = m_entries.at(index.row());

    switch (role) {
    case Qt::DisplayRole:
        switch (index.column()) {
        case NameColumn:
            return e.isParent ? QStringLiteral("..") : e.name;
        case SizeColumn:
            return e.isDir ? QString() : formatSize(e.size);
        case TimeColumn:
            return e.modified.isValid() ? e.modified.toString("yyyy-MM-dd HH:mm") : QString();
        case PermsColumn:
            return e.perms;
        default:
            break;
        }
        break;
    case Qt::DecorationRole:
        if (index.column() == NameColumn) {
            if (e.isParent)
                return m_dirIcon;
            return e.isDir ? m_dirIcon : m_fileIcon;
        }
        break;
    case Qt::TextAlignmentRole:
        if (index.column() == SizeColumn)
            return int(Qt::AlignRight | Qt::AlignVCenter);
        if (index.column() == TimeColumn || index.column() == PermsColumn)
            return int(Qt::AlignCenter);
        return int(Qt::AlignLeft | Qt::AlignVCenter);
    case Qt::ForegroundRole:
        if (Theme::isDark()) {
            if (e.isParent)
                return QColor("#7f8fa4");
            if (index.column() == SizeColumn || index.column() == TimeColumn || index.column() == PermsColumn)
                return QColor("#8695a9");
            return QColor("#cfdae8");
        }
        if (e.isParent)
            return QColor("#8a96a8");
        if (index.column() == SizeColumn || index.column() == TimeColumn || index.column() == PermsColumn)
            return QColor("#7d8a99");
        return QColor("#1f2b3a");
    case Qt::ToolTipRole:
        return e.isParent ? QStringLiteral("返回上级目录") : e.path;
    default:
        break;
    }
    return QVariant();
}

QVariant EntryTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return QVariant();
    switch (section) {
    case NameColumn:
        return QStringLiteral("名称");
    case SizeColumn:
        return QStringLiteral("大小");
    case TimeColumn:
        return QStringLiteral("修改时间");
    case PermsColumn:
        return m_remote ? QStringLiteral("权限") : QStringLiteral("属性");
    default:
        return QVariant();
    }
}

// 必须显式声明可拖动，否则 QAbstractItemView 不会启动拖拽
Qt::ItemFlags EntryTableModel::flags(const QModelIndex& index) const
{
    Qt::ItemFlags f = QAbstractTableModel::flags(index);
    if (index.isValid())
        f |= Qt::ItemIsDragEnabled;
    return f;
}

void EntryTableModel::sort(int column, Qt::SortOrder order)
{
    beginResetModel();
    std::stable_sort(m_entries.begin(), m_entries.end(), [=](const Entry& a, const Entry& b) {
        if (a.isParent != b.isParent)
            return a.isParent; // ".." 始终在最前
        if (a.isDir != b.isDir)
            return a.isDir; // 目录优先
        bool less = false;
        switch (column) {
        case SizeColumn:
            less = a.size < b.size;
            break;
        case TimeColumn:
            less = a.modified < b.modified;
            break;
        case PermsColumn:
            less = a.perms < b.perms;
            break;
        default:
            less = a.name.compare(b.name, Qt::CaseInsensitive) < 0;
            break;
        }
        return order == Qt::AscendingOrder ? less : !less;
    });
    endResetModel();
}

void EntryTableModel::setEntries(const QVector<Entry>& entries)
{
    beginResetModel();
    m_entries = entries;
    endResetModel();
}