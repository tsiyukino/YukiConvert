#ifndef TASKSELECTION_H
#define TASKSELECTION_H

#include <QWidget>
#include <QTabWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QButtonGroup>

class TaskSelectionPanel : public QWidget
{
    Q_OBJECT

public:
    enum Category { VIDEO, AUDIO, IMAGE, DOCUMENT };

    enum Task {
        // Video tasks (0-6)
        VIDEO_TO_MP4 = 0,
        VIDEO_TO_MKV = 1,
        VIDEO_TO_GIF = 2,
        VIDEO_TO_WEBM = 3,
        VIDEO_COMBINE = 4,
        VIDEO_ADD_AUDIO = 5,
        VIDEO_EXTRACT_AUDIO = 6,

        // Audio tasks (7-13)
        AUDIO_TO_MP3 = 7,
        AUDIO_TO_WMA = 8,
        AUDIO_TO_M4A = 9,
        AUDIO_TO_FLAC = 10,
        AUDIO_TO_WAV = 11,
        AUDIO_COMBINE = 12,
        AUDIO_TTS = 13,

        // Image tasks (14-18)
        IMAGE_TO_PNG = 14,
        IMAGE_TO_JPG = 15,
        IMAGE_TO_BMP = 16,
        IMAGE_TO_WEBP = 17,
        IMAGE_TO_ICO = 18,

        // Document tasks (19-26)
        PDF_COMBINE = 19,
        PDF_TO_IMAGE = 20,
        PDF_TO_TEXT = 21,
        PDF_TO_DOCX = 22,
        PDF_TO_EXCEL = 23,
        PDF_TO_MOBI = 24,
        PDF_TO_EPUB = 25,
        DOCX_TO_PDF = 26
    };

    explicit TaskSelectionPanel(QWidget *parent = nullptr);

    Task currentTask() const { return m_currentTask; }
    QString taskName(Task task) const;

signals:
    void taskSelected(Task task);

private slots:
    void onTaskButtonClicked(int id);

private:
    void setupVideoTasks(QWidget *container);
    void setupAudioTasks(QWidget *container);
    void setupImageTasks(QWidget *container);
    void setupDocumentTasks(QWidget *container);
    QPushButton* createTaskButton(const QString &text, Task task);

    QTabWidget *m_categoryTabs;
    QButtonGroup *m_taskButtons;
    Task m_currentTask;
};

#endif // TASKSELECTION_H
