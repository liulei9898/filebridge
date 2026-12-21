#include "fileview.h"

#include <QApplication>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDragLeaveEvent>
#include <QDropEvent>
#include <QFont>
#include <QFontMetrics>
#include <QHeaderView>
#include <QMimeData>
#include <QPainter>
#include <QStyle>
#include <QUrl>

#include "entrytablemodel.h"
#include "i18n.h"

const char* const kRemoteMimeType = "application/x-filebridge-remote";

namespace {

// 远程文件拖出用：拖拽开始时立即提供内部移动所需的远程路径，
// 只有当目标程序（如资源管理器）真正索取 text/uri-list 时才触发下载副本。
class RemoteDragMimeData : public QMimeData {
public:
    RemoteDragMimeData(QStringList remotePaths, std::function<QStringList(const QStringList&)> provider)
        : m_remotePaths(std::move(remotePaths)), m_provider(std::move(provider))
    {
        setData(kRemoteMimeType, m_remotePaths.join('\n').toUtf8());
        setText(m_remotePaths.join('\n'));
    }

    QStringList formats() const override
    {
        QStringList result = QMimeData::formats();
        result << QStringLiteral("text/uri-list");
        return result;
    }

    bool hasFormat(const QString& mime) const override
    {
        if (mime == QLatin1String("text/uri-list"))
            return m_provider != nullptr;
        return QMimeData::hasFormat(mime);
    }

protected:
    QVariant retrieveData(const QString& mime, QVariant::Type type) const override
    {
        if (mime == QLatin1String("text/uri-list") && m_provider && m_localUris.isEmpty()) {
            const QStringList locals = m_provider(m_remotePaths);
            QList<QUrl> urls;
            for (const QString& path : locals)
                urls.append(QUrl::fromLocalFile(path));
            if (!urls.isEmpty()) {
                m_localUris = urls;
                const_cast<RemoteDragMimeData*>(this)->setUrls(urls);
            }
        }
        return QMimeData::retrieveData(mime, type);
    }

private:
    QStringList m_remotePaths;
    std::function<QStringList(const QStringList&)> m_provider;
    mutable QList<QUrl> m_localUris;
};

} // namespace

FileView::FileView(bool remote, QWidget* parent)
    : QTableView(parent), m_remote(remote)
{
    setSelectionBehavior(QAbstractItemView::SelectRows);
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setShowGrid(false);
    setWordWrap(false);
    setDragEnabled(true);
    setAcceptDrops(true);
    setDropIndicatorShown(false);
    setDragDropMode(QAbstractItemView::DragDrop);
    setDefaultDropAction(Qt::CopyAction);
    setAlternatingRowColors(false);
    setIconSize(QSize(18, 18));
    verticalHeader()->hide();
    verticalHeader()->setDefaultSectionSize(32);
    horizontalHeader()->setHighlightSections(false);
    horizontalHeader()->setStretchLastSection(false);
    horizontalHeader()->setFixedHeight(34);

    connect(this, &QTableView::doubleClicked, this, [this](const QModelIndex& index) {
        auto* model = qobject_cast<EntryTableModel*>(this->model());
        if (model && index.isValid() && index.row() < model->entries().size())
            emit entryActivated(model->entryAt(index.row()));
    });
}

void FileView::setModel(QAbstractItemModel* model)
{
    QTableView::setModel(model);

    // 列宽必须在设置模型之后生效
    setColumnWidth(EntryTableModel::NameColumn, 240);
    setColumnWidth(EntryTableModel::SizeColumn, 80);
    setColumnWidth(EntryTableModel::TimeColumn, 145);
    setColumnWidth(EntryTableModel::PermsColumn, 95);
}

QVector<Entry> FileView::selectedEntries() const
{
    QVector<Entry> result;
    auto* entryModel = qobject_cast<EntryTableModel*>(model());
    if (!entryModel)
        return result;
    const QModelIndexList rows = selectionModel() ? selectionModel()->selectedRows() : QModelIndexList();
    for (const QModelIndex& index : rows) {
        if (index.row() >= 0 && index.row() < entryModel->entries().size())
            result.append(entryModel->entryAt(index.row()));
    }
    return result;
}

void FileView::startDrag(Qt::DropActions supportedActions)
{
    Q_UNUSED(supportedActions);
    auto* entryModel = qobject_cast<EntryTableModel*>(model());
    if (!entryModel)
        return;

    const QModelIndexList rows = selectionModel()->selectedRows();
    QStringList paths;
    for (const QModelIndex& index : rows) {
        if (index.row() >= 0 && index.row() < entryModel->entries().size()) {
            const Entry& e = entryModel->entryAt(index.row());
            if (!e.isParent)
                paths.append(e.path);
        }
    }
    if (paths.isEmpty())
        return;

    QMimeData* mime = nullptr;
    if (m_remote) {
        // 远程项：既能被本程序内部处理（移动/下载），也能拖到资源管理器时按需生成副本
        mime = new RemoteDragMimeData(paths, m_dragOutProvider);
    } else {
        mime = new QMimeData;
        QList<QUrl> urls;
        for (const QString& path : paths)
            urls.append(QUrl::fromLocalFile(path));
        mime->setUrls(urls);
    }

    auto* drag = new QDrag(this);
    drag->setMimeData(mime);

    // 拖动时显示项目数量的小气泡
    const QString text = I18n::t("%1 个项目").arg(paths.size());
    QFont font = QApplication::font();
    font.setPointSizeF(9);
    QFontMetrics metrics(font);
    const QSize size = metrics.size(Qt::TextSingleLine, text) + QSize(22, 14);
    QPixmap pixmap(size);
    pixmap.fill(Qt::transparent);
    {
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QColor("#2f6feb"));
        painter.setBrush(QColor(47, 111, 235, 40));
        painter.drawRoundedRect(QRectF(0.5, 0.5, size.width() - 1.0, size.height() - 1.0), 6, 6);
        painter.setPen(QColor("#1f4f9e"));
        painter.setFont(font);
        painter.drawText(pixmap.rect(), Qt::AlignCenter, text);
    }
    drag->setPixmap(pixmap);
    drag->setHotSpot(QPoint(pixmap.width() / 2, pixmap.height() / 2));

    drag->exec(Qt::CopyAction | Qt::MoveAction);
}

void FileView::dragEnterEvent(QDragEnterEvent* event)
{
    const QMimeData* mime = event->mimeData();
    const bool accept = m_remote ? (mime->hasFormat(kRemoteMimeType) || mime->hasUrls())
                                 : mime->hasFormat(kRemoteMimeType);
    setDropHighlight(accept);
    if (accept)
        event->acceptProposedAction();
    else
        event->ignore();
}

void FileView::dragMoveEvent(QDragMoveEvent* event)
{
    const QMimeData* mime = event->mimeData();
    const bool accept = m_remote ? (mime->hasFormat(kRemoteMimeType) || mime->hasUrls())
                                 : mime->hasFormat(kRemoteMimeType);
    if (accept)
        event->acceptProposedAction();
    else
        event->ignore();
}

void FileView::dragLeaveEvent(QDragLeaveEvent* event)
{
    setDropHighlight(false);
    QTableView::dragLeaveEvent(event);
}

// 拖拽进入时给所属面板加虚线高亮，松手后取消
void FileView::setDropHighlight(bool on)
{
    QWidget* panel = parentWidget();
    if (!panel || panel->property("dragActive").toBool() == on)
        return;
    panel->setProperty("dragActive", on);
    panel->style()->unpolish(panel);
    panel->style()->polish(panel);
    panel->update();
}

void FileView::dropEvent(QDropEvent* event)
{
    setDropHighlight(false);
    const QMimeData* mime = event->mimeData();

    // 若拖到某个文件夹行上，则放进该文件夹；否则放进当前目录
    QString targetDir;
    auto* entryModel = qobject_cast<EntryTableModel*>(model());
    const QModelIndex dropIndex = indexAt(event->pos());
    if (entryModel && dropIndex.isValid() && dropIndex.row() < entryModel->entries().size()) {
        const Entry& target = entryModel->entryAt(dropIndex.row());
        if (target.isDir)
            targetDir = target.isParent ? QString() : target.path;
    }

    if (m_remote) {
        if (mime->hasFormat(kRemoteMimeType)) {
            const QStringList paths = QString::fromUtf8(mime->data(kRemoteMimeType)).split('\n', Qt::SkipEmptyParts);
            if (!paths.isEmpty()) {
                emit droppedOnRemote(paths, true, targetDir);
                event->acceptProposedAction();
                return;
            }
        }
        if (mime->hasUrls()) {
            QStringList localPaths;
            for (const QUrl& url : mime->urls()) {
                if (url.isLocalFile())
                    localPaths.append(url.toLocalFile());
            }
            if (!localPaths.isEmpty()) {
                emit droppedOnRemote(localPaths, false, targetDir);
                event->acceptProposedAction();
                return;
            }
        }
        event->ignore();
        return;
    }

    if (mime->hasFormat(kRemoteMimeType)) {
        const QStringList paths = QString::fromUtf8(mime->data(kRemoteMimeType)).split('\n', Qt::SkipEmptyParts);
        if (!paths.isEmpty()) {
            emit droppedOnLocal(paths, targetDir);
            event->acceptProposedAction();
            return;
        }
    }
    event->ignore();
}