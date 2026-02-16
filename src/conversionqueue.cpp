#include "conversionqueue.h"
#include "ffmpegconverter.h"
#include "documentconverter.h"
#include "imageconverter.h"
#include <QThread>
#include <QFileInfo>
#include <QDir>
#include <QDebug>

ConversionQueue::ConversionQueue(QObject *parent)
    : QObject(parent)
    , m_ffmpegConverter(new FFmpegConverter(this))
    , m_documentConverter(new DocumentConverter(this))
    , m_imageConverter(new ImageConverter(this))
    , m_workerThread(nullptr)
    , m_currentIndex(0)
    , m_totalItems(0)
    , m_shouldStop(false)
    , m_isRunning(false)
{
}

ConversionQueue::~ConversionQueue()
{
    stopConversion();
}

void ConversionQueue::startConversion(const QList<QueueItem> &items,
                                     const QString &outputDir,
                                     const QMap<QString, QVariant> &globalParams)
{
    if (m_isRunning) {
        qDebug() << "Conversion already running";
        return;
    }

    m_originalItems = items;
    m_outputDir = outputDir;
    m_currentIndex = 0;
    m_totalItems = items.size();
    m_shouldStop = false;
    m_isRunning = true;

    // Clear work queue and populate with items
    m_workQueue.clear();
    for (QueueItem item : items) {
        // Merge global parameters
        for (auto it = globalParams.begin(); it != globalParams.end(); ++it) {
            if (!item.parameters.contains(it.key())) {
                item.parameters[it.key()] = it.value();
            }
        }
        m_workQueue.enqueue(item);
    }

    // Start processing
    processNext();
}

void ConversionQueue::stopConversion()
{
    m_shouldStop = true;
    m_isRunning = false;
}

QString ConversionQueue::generateOutputPath(const QueueItem &item)
{
    QFileInfo inputInfo(item.filePath);
    QString baseName = inputInfo.baseName();
    QString extension = "mp4"; // Default

    // Determine extension based on task
    // This maps to TaskSelectionPanel::Task enum values
    // We'll use magic numbers for now, will be replaced with proper enum
    int task = item.targetTask;

    if (task >= 0 && task <= 3) { // Video tasks
        QStringList videoExts = {"mp4", "mkv", "gif", "webm"};
        if (task < videoExts.size()) {
            extension = videoExts[task];
        }
    } else if (task >= 7 && task <= 11) { // Audio tasks
        QStringList audioExts = {"mp3", "wma", "m4a", "flac", "wav"};
        int audioIndex = task - 7;
        if (audioIndex < audioExts.size()) {
            extension = audioExts[audioIndex];
        }
    } else if (task >= 14 && task <= 18) { // Image tasks
        QStringList imageExts = {"png", "jpg", "bmp", "webp", "ico"};
        int imageIndex = task - 14;
        if (imageIndex < imageExts.size()) {
            extension = imageExts[imageIndex];
        }
    }

    QString outputPath = QDir(m_outputDir).filePath(baseName + "." + extension);

    // Handle duplicates
    int counter = 1;
    while (QFile::exists(outputPath)) {
        outputPath = QDir(m_outputDir).filePath(
            QString("%1_%2.%3").arg(baseName).arg(counter).arg(extension)
        );
        counter++;
    }

    return outputPath;
}

bool ConversionQueue::processItem(const QueueItem &item)
{
    int task = item.targetTask;

    // Route to appropriate processor based on task
    if (task >= 0 && task <= 6) { // Video tasks (0-6)
        return processVideoTask(item);
    } else if (task >= 7 && task <= 13) { // Audio tasks (7-13)
        return processAudioTask(item);
    } else if (task >= 14 && task <= 18) { // Image tasks (14-18)
        return processImageTask(item);
    } else if (task >= 19 && task <= 26) { // Document tasks (19-26)
        return processDocumentTask(item);
    }

    return false;
}

bool ConversionQueue::processVideoTask(const QueueItem &item)
{
    QString outputPath = generateOutputPath(item);
    int task = item.targetTask;

    bool success = false;

    switch (task) {
        case 0: // VIDEO_TO_MP4
            success = m_ffmpegConverter->convertVideo(item.filePath, outputPath, "mp4", item.parameters);
            break;
        case 1: // VIDEO_TO_MKV
            success = m_ffmpegConverter->convertVideo(item.filePath, outputPath, "mkv", item.parameters);
            break;
        case 2: // VIDEO_TO_GIF
            success = m_ffmpegConverter->convertVideo(item.filePath, outputPath, "gif", item.parameters);
            break;
        case 3: // VIDEO_TO_WEBM
            success = m_ffmpegConverter->convertVideo(item.filePath, outputPath, "webm", item.parameters);
            break;
        case 4: // VIDEO_COMBINE
            // This would need multiple input files - handled specially
            success = false;
            break;
        case 5: // VIDEO_ADD_AUDIO
            // This would need video + audio input - handled specially
            success = false;
            break;
        case 6: // VIDEO_EXTRACT_AUDIO
            success = m_ffmpegConverter->extractAudio(item.filePath, outputPath, "mp3");
            break;
        default:
            success = false;
    }

    return success;
}

bool ConversionQueue::processAudioTask(const QueueItem &item)
{
    QString outputPath = generateOutputPath(item);
    int task = item.targetTask;

    bool success = false;

    switch (task) {
        case 7: // AUDIO_TO_MP3
            success = m_ffmpegConverter->convertAudio(item.filePath, outputPath, "mp3", item.parameters);
            break;
        case 8: // AUDIO_TO_WMA
            success = m_ffmpegConverter->convertAudio(item.filePath, outputPath, "wma", item.parameters);
            break;
        case 9: // AUDIO_TO_M4A
            success = m_ffmpegConverter->convertAudio(item.filePath, outputPath, "m4a", item.parameters);
            break;
        case 10: // AUDIO_TO_FLAC
            success = m_ffmpegConverter->convertAudio(item.filePath, outputPath, "flac", item.parameters);
            break;
        case 11: // AUDIO_TO_WAV
            success = m_ffmpegConverter->convertAudio(item.filePath, outputPath, "wav", item.parameters);
            break;
        case 12: // AUDIO_COMBINE
            // Multiple inputs - handled specially
            success = false;
            break;
        case 13: // AUDIO_TTS
            // Text input instead of file - handled specially
            success = false;
            break;
        default:
            success = false;
    }

    return success;
}

bool ConversionQueue::processImageTask(const QueueItem &item)
{
    QString outputPath = generateOutputPath(item);
    int task = item.targetTask;

    // Load image
    QPixmap image(item.filePath);
    if (image.isNull()) {
        return false;
    }

    QString format;
    switch (task) {
        case 14: format = "PNG"; break;
        case 15: format = "JPG"; break;
        case 16: format = "BMP"; break;
        case 17: format = "WEBP"; break;
        case 18: format = "ICO"; break;
        default: return false;
    }

    // Convert settings map from QWidget* to QVariant for ImageConverter
    QMap<QString, QWidget*> settingsWidgets;
    // Note: This is a limitation - we need to refactor ImageConverter too
    // For now, we'll create dummy widgets or refactor ImageConverter

    return m_imageConverter->convertImage(image, outputPath, format, settingsWidgets);
}

bool ConversionQueue::processDocumentTask(const QueueItem &item)
{
    QString outputPath = generateOutputPath(item);
    int task = item.targetTask;

    bool success = false;

    switch (task) {
        case 19: // PDF_COMBINE
            // Multiple inputs - handled specially
            success = false;
            break;
        case 20: // PDF_TO_IMAGE
            success = m_documentConverter->pdfToImage(item.filePath, m_outputDir, item.parameters);
            break;
        case 21: // PDF_TO_TEXT
            success = m_documentConverter->pdfToText(item.filePath, outputPath);
            break;
        case 22: // PDF_TO_DOCX
            success = m_documentConverter->pdfToDocx(item.filePath, outputPath);
            break;
        case 23: // PDF_TO_EXCEL
            success = m_documentConverter->pdfToExcel(item.filePath, outputPath);
            break;
        case 24: // PDF_TO_MOBI
            success = m_documentConverter->pdfToMobi(item.filePath, outputPath);
            break;
        case 25: // PDF_TO_EPUB
            success = m_documentConverter->pdfToEpub(item.filePath, outputPath);
            break;
        case 26: // DOCX_TO_PDF
            success = m_documentConverter->docxToPdf(item.filePath, outputPath);
            break;
        default:
            success = false;
    }

    return success;
}

void ConversionQueue::processNext()
{
    if (m_shouldStop || m_workQueue.isEmpty()) {
        m_isRunning = false;
        emit conversionFinished();
        return;
    }

    QueueItem item = m_workQueue.dequeue();
    QString outputPath = generateOutputPath(item);

    emit progress(m_currentIndex + 1, m_totalItems);

    bool success = processItem(item);

    QString errorMsg = success ? "" : "Conversion failed";
    emit itemCompleted(m_currentIndex, success, outputPath, errorMsg);

    m_currentIndex++;

    // Process next item
    QMetaObject::invokeMethod(this, "processNext", Qt::QueuedConnection);
}
