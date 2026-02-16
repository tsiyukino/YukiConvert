#include "filequeue.h"
#include <QVBoxLayout>
#include <QDragEnterEvent>
#include <QMimeData>
#include <QFileInfo>
#include <QStyle>

FileQueuePanel::FileQueuePanel(QWidget *parent)
    : QWidget(parent)
    , m_queueListWidget(new QListWidget(this))
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_queueListWidget->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_queueListWidget->setAlternatingRowColors(true);
    layout->addWidget(m_queueListWidget);

    // Enable drag and drop
    setAcceptDrops(true);
    m_queueListWidget->setAcceptDrops(true);

    connect(m_queueListWidget, &QListWidget::itemSelectionChanged,
            this, &FileQueuePanel::onItemSelectionChanged);
}

QString FileQueuePanel::detectFormat(const QString &filePath)
{
    QString ext = QFileInfo(filePath).suffix().toLower();

    // Video formats
    if (ext == "mp4" || ext == "avi" || ext == "mkv" || ext == "mov" ||
        ext == "wmv" || ext == "flv" || ext == "webm" || ext == "m4v") {
        return "Video (" + ext.toUpper() + ")";
    }

    // Audio formats
    if (ext == "mp3" || ext == "wav" || ext == "flac" || ext == "m4a" ||
        ext == "wma" || ext == "aac" || ext == "ogg" || ext == "opus") {
        return "Audio (" + ext.toUpper() + ")";
    }

    // Image formats
    if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "bmp" ||
        ext == "gif" || ext == "webp" || ext == "svg" || ext == "ico") {
        return "Image (" + ext.toUpper() + ")";
    }

    // Document formats
    if (ext == "pdf") {
        return "PDF";
    }
    if (ext == "docx" || ext == "doc") {
        return "Word Document";
    }
    if (ext == "xlsx" || ext == "xls") {
        return "Excel Document";
    }

    return "Unknown (" + ext.toUpper() + ")";
}

QIcon FileQueuePanel::getStatusIcon(QueueItem::Status status)
{
    switch (status) {
        case QueueItem::PENDING:
            return style()->standardIcon(QStyle::SP_MessageBoxQuestion);
        case QueueItem::PROCESSING:
            return style()->standardIcon(QStyle::SP_BrowserReload);
        case QueueItem::COMPLETED:
            return style()->standardIcon(QStyle::SP_DialogApplyButton);
        case QueueItem::FAILED:
            return style()->standardIcon(QStyle::SP_DialogCancelButton);
        default:
            return QIcon();
    }
}

void FileQueuePanel::addFiles(const QStringList &paths, TaskSelectionPanel::Task currentTask)
{
    for (const QString &path : paths) {
        QueueItem item;
        item.filePath = path;
        item.detectedFormat = detectFormat(path);
        item.targetTask = static_cast<int>(currentTask);
        item.status = QueueItem::PENDING;

        m_queue.append(item);

        // Add to list widget
        QFileInfo fileInfo(path);
        QString displayText = QString("%1 [%2]")
            .arg(fileInfo.fileName())
            .arg(item.detectedFormat);

        QListWidgetItem *listItem = new QListWidgetItem(getStatusIcon(item.status), displayText);
        m_queueListWidget->addItem(listItem);
    }

    emit queueChanged();
}

void FileQueuePanel::removeSelected()
{
    QList<QListWidgetItem*> selectedItems = m_queueListWidget->selectedItems();
    if (selectedItems.isEmpty()) {
        return;
    }

    // Remove in reverse order to avoid index issues
    QList<int> indices;
    for (QListWidgetItem *item : selectedItems) {
        int row = m_queueListWidget->row(item);
        indices.append(row);
    }

    std::sort(indices.begin(), indices.end(), std::greater<int>());

    for (int row : indices) {
        delete m_queueListWidget->takeItem(row);
        m_queue.removeAt(row);
    }

    emit queueChanged();
}

void FileQueuePanel::clearAll()
{
    m_queueListWidget->clear();
    m_queue.clear();
    emit queueChanged();
}

void FileQueuePanel::updateItemStatus(int index, QueueItem::Status status, const QString &outputPath)
{
    if (index < 0 || index >= m_queue.size()) {
        return;
    }

    m_queue[index].status = status;
    if (!outputPath.isEmpty()) {
        m_queue[index].outputPath = outputPath;
    }

    updateListItem(index);
}

void FileQueuePanel::updateListItem(int index)
{
    if (index < 0 || index >= m_queue.size()) {
        return;
    }

    QListWidgetItem *listItem = m_queueListWidget->item(index);
    if (!listItem) {
        return;
    }

    const QueueItem &item = m_queue[index];
    QFileInfo fileInfo(item.filePath);

    QString statusText;
    switch (item.status) {
        case QueueItem::PENDING:
            statusText = "Pending";
            break;
        case QueueItem::PROCESSING:
            statusText = "Processing...";
            break;
        case QueueItem::COMPLETED:
            statusText = "Done";
            break;
        case QueueItem::FAILED:
            statusText = "Failed";
            break;
    }

    QString displayText = QString("%1 [%2] - %3")
        .arg(fileInfo.fileName())
        .arg(item.detectedFormat)
        .arg(statusText);

    listItem->setText(displayText);
    listItem->setIcon(getStatusIcon(item.status));
}

void FileQueuePanel::onItemSelectionChanged()
{
    QList<QListWidgetItem*> selected = m_queueListWidget->selectedItems();
    if (!selected.isEmpty()) {
        int index = m_queueListWidget->row(selected.first());
        emit fileSelected(index);
    }
}

void FileQueuePanel::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void FileQueuePanel::dragMoveEvent(QDragMoveEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void FileQueuePanel::dropEvent(QDropEvent *event)
{
    const QMimeData *mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        QStringList paths;
        for (const QUrl &url : mimeData->urls()) {
            if (url.isLocalFile()) {
                paths.append(url.toLocalFile());
            }
        }
        if (!paths.isEmpty()) {
            emit filesDropped(paths);
        }
        event->acceptProposedAction();
    }
}
