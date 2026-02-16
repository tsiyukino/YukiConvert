#ifndef FILEQUEUE_H
#define FILEQUEUE_H

#include <QWidget>
#include <QListWidget>
#include <QList>
#include <QString>
#include <QMap>
#include <QVariant>
#include "taskselection.h"
#include "conversionqueue.h"

class FileQueuePanel : public QWidget
{
    Q_OBJECT

public:
    explicit FileQueuePanel(QWidget *parent = nullptr);

    void addFiles(const QStringList &paths, TaskSelectionPanel::Task currentTask);
    void removeSelected();
    void clearAll();
    QList<QueueItem> getQueue() const { return m_queue; }
    void updateItemStatus(int index, QueueItem::Status status, const QString &outputPath = QString());

signals:
    void queueChanged();
    void fileSelected(int index);
    void filesDropped(const QStringList &paths);

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void onItemSelectionChanged();

private:
    QString detectFormat(const QString &filePath);
    QIcon getStatusIcon(QueueItem::Status status);
    void updateListItem(int index);

    QListWidget *m_queueListWidget;
    QList<QueueItem> m_queue;
};

#endif // FILEQUEUE_H
