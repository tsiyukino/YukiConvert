#ifndef CONVERSIONQUEUE_H
#define CONVERSIONQUEUE_H

#include <QObject>
#include <QQueue>
#include <QMap>
#include <QVariant>
#include <QString>

// Forward declarations
class FFmpegConverter;
class DocumentConverter;
class ImageConverter;
class QThread;

// QueueItem struct needs to be defined before use
struct QueueItem {
    QString filePath;
    QString detectedFormat;
    int targetTask; // TaskSelectionPanel::Task enum value
    QMap<QString, QVariant> parameters;
    enum Status { PENDING, PROCESSING, COMPLETED, FAILED } status;
    QString outputPath;
    QString errorMessage;
};

class ConversionQueue : public QObject
{
    Q_OBJECT

public:
    explicit ConversionQueue(QObject *parent = nullptr);
    ~ConversionQueue();

    void startConversion(const QList<QueueItem> &items,
                        const QString &outputDir,
                        const QMap<QString, QVariant> &globalParams);
    void stopConversion();
    bool isRunning() const { return m_isRunning; }

signals:
    void progress(int current, int total);
    void itemCompleted(int index, bool success, const QString &outputPath, const QString &error);
    void conversionFinished();

private slots:
    void processNext();

private:
    FFmpegConverter *m_ffmpegConverter;
    DocumentConverter *m_documentConverter;
    ImageConverter *m_imageConverter;

    QThread *m_workerThread;
    QQueue<QueueItem> m_workQueue;
    QList<QueueItem> m_originalItems;
    QString m_outputDir;
    int m_currentIndex;
    int m_totalItems;
    bool m_shouldStop;
    bool m_isRunning;

    QString generateOutputPath(const QueueItem &item);
    bool processItem(const QueueItem &item);
    bool processVideoTask(const QueueItem &item);
    bool processAudioTask(const QueueItem &item);
    bool processImageTask(const QueueItem &item);
    bool processDocumentTask(const QueueItem &item);
};

#endif // CONVERSIONQUEUE_H
