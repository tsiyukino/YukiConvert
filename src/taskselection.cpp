#include "taskselection.h"
#include <QScrollArea>
#include <QLabel>

TaskSelectionPanel::TaskSelectionPanel(QWidget *parent)
    : QWidget(parent)
    , m_categoryTabs(new QTabWidget(this))
    , m_taskButtons(new QButtonGroup(this))
    , m_currentTask(VIDEO_TO_MP4)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Setup category tabs
    m_categoryTabs->setTabPosition(QTabWidget::North);

    // Video tab
    QWidget *videoWidget = new QWidget();
    QScrollArea *videoScroll = new QScrollArea();
    videoScroll->setWidgetResizable(true);
    videoScroll->setWidget(videoWidget);
    setupVideoTasks(videoWidget);
    m_categoryTabs->addTab(videoScroll, "Video");

    // Audio tab
    QWidget *audioWidget = new QWidget();
    QScrollArea *audioScroll = new QScrollArea();
    audioScroll->setWidgetResizable(true);
    audioScroll->setWidget(audioWidget);
    setupAudioTasks(audioWidget);
    m_categoryTabs->addTab(audioScroll, "Audio");

    // Image tab
    QWidget *imageWidget = new QWidget();
    QScrollArea *imageScroll = new QScrollArea();
    imageScroll->setWidgetResizable(true);
    imageScroll->setWidget(imageWidget);
    setupImageTasks(imageWidget);
    m_categoryTabs->addTab(imageScroll, "Image");

    // Document tab
    QWidget *documentWidget = new QWidget();
    QScrollArea *documentScroll = new QScrollArea();
    documentScroll->setWidgetResizable(true);
    documentScroll->setWidget(documentWidget);
    setupDocumentTasks(documentWidget);
    m_categoryTabs->addTab(documentScroll, "Document");

    mainLayout->addWidget(m_categoryTabs);

    // Connect button group signal
    connect(m_taskButtons, QOverload<int>::of(&QButtonGroup::idClicked),
            this, &TaskSelectionPanel::onTaskButtonClicked);

    // Set fixed width for sidebar
    setFixedWidth(220);
}

void TaskSelectionPanel::setupVideoTasks(QWidget *container)
{
    QVBoxLayout *layout = new QVBoxLayout(container);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(4);

    QLabel *formatLabel = new QLabel("Convert To:");
    formatLabel->setStyleSheet("font-weight: bold; color: #888;");
    layout->addWidget(formatLabel);

    layout->addWidget(createTaskButton("MP4", VIDEO_TO_MP4));
    layout->addWidget(createTaskButton("MKV", VIDEO_TO_MKV));
    layout->addWidget(createTaskButton("GIF", VIDEO_TO_GIF));
    layout->addWidget(createTaskButton("WEBM", VIDEO_TO_WEBM));

    layout->addSpacing(12);
    QLabel *operationsLabel = new QLabel("Operations:");
    operationsLabel->setStyleSheet("font-weight: bold; color: #888;");
    layout->addWidget(operationsLabel);

    layout->addWidget(createTaskButton("Combine Videos", VIDEO_COMBINE));
    layout->addWidget(createTaskButton("Add Audio to Video", VIDEO_ADD_AUDIO));
    layout->addWidget(createTaskButton("Extract Audio", VIDEO_EXTRACT_AUDIO));

    layout->addStretch();
}

void TaskSelectionPanel::setupAudioTasks(QWidget *container)
{
    QVBoxLayout *layout = new QVBoxLayout(container);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(4);

    QLabel *formatLabel = new QLabel("Convert To:");
    formatLabel->setStyleSheet("font-weight: bold; color: #888;");
    layout->addWidget(formatLabel);

    layout->addWidget(createTaskButton("MP3", AUDIO_TO_MP3));
    layout->addWidget(createTaskButton("WMA", AUDIO_TO_WMA));
    layout->addWidget(createTaskButton("M4A", AUDIO_TO_M4A));
    layout->addWidget(createTaskButton("FLAC", AUDIO_TO_FLAC));
    layout->addWidget(createTaskButton("WAV", AUDIO_TO_WAV));

    layout->addSpacing(12);
    QLabel *operationsLabel = new QLabel("Operations:");
    operationsLabel->setStyleSheet("font-weight: bold; color: #888;");
    layout->addWidget(operationsLabel);

    layout->addWidget(createTaskButton("Combine Audio Files", AUDIO_COMBINE));
    layout->addWidget(createTaskButton("Text to Speech", AUDIO_TTS));

    layout->addStretch();
}

void TaskSelectionPanel::setupImageTasks(QWidget *container)
{
    QVBoxLayout *layout = new QVBoxLayout(container);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(4);

    QLabel *formatLabel = new QLabel("Convert To:");
    formatLabel->setStyleSheet("font-weight: bold; color: #888;");
    layout->addWidget(formatLabel);

    layout->addWidget(createTaskButton("PNG", IMAGE_TO_PNG));
    layout->addWidget(createTaskButton("JPG", IMAGE_TO_JPG));
    layout->addWidget(createTaskButton("BMP", IMAGE_TO_BMP));
    layout->addWidget(createTaskButton("WEBP", IMAGE_TO_WEBP));
    layout->addWidget(createTaskButton("ICO", IMAGE_TO_ICO));

    layout->addStretch();
}

void TaskSelectionPanel::setupDocumentTasks(QWidget *container)
{
    QVBoxLayout *layout = new QVBoxLayout(container);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(4);

    QLabel *pdfLabel = new QLabel("PDF Operations:");
    pdfLabel->setStyleSheet("font-weight: bold; color: #888;");
    layout->addWidget(pdfLabel);

    layout->addWidget(createTaskButton("Combine PDFs", PDF_COMBINE));
    layout->addWidget(createTaskButton("PDF to Images", PDF_TO_IMAGE));
    layout->addWidget(createTaskButton("PDF to Text", PDF_TO_TEXT));
    layout->addWidget(createTaskButton("PDF to DOCX", PDF_TO_DOCX));
    layout->addWidget(createTaskButton("PDF to Excel", PDF_TO_EXCEL));
    layout->addWidget(createTaskButton("PDF to MOBI", PDF_TO_MOBI));
    layout->addWidget(createTaskButton("PDF to EPUB", PDF_TO_EPUB));

    layout->addSpacing(12);
    QLabel *docLabel = new QLabel("Document Conversion:");
    docLabel->setStyleSheet("font-weight: bold; color: #888;");
    layout->addWidget(docLabel);

    layout->addWidget(createTaskButton("DOCX to PDF", DOCX_TO_PDF));

    layout->addStretch();
}

QPushButton* TaskSelectionPanel::createTaskButton(const QString &text, Task task)
{
    QPushButton *button = new QPushButton(text);
    button->setCheckable(true);
    button->setFlat(true);
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(32);

    // Style the button
    button->setStyleSheet(R"(
        QPushButton {
            text-align: left;
            padding-left: 12px;
            border: none;
            border-radius: 4px;
            background: transparent;
        }
        QPushButton:hover {
            background: rgba(255, 255, 255, 0.1);
        }
        QPushButton:checked {
            background: #4CAF50;
            font-weight: bold;
        }
    )");

    m_taskButtons->addButton(button, static_cast<int>(task));

    // Select first button by default
    if (task == VIDEO_TO_MP4) {
        button->setChecked(true);
    }

    return button;
}

void TaskSelectionPanel::onTaskButtonClicked(int id)
{
    m_currentTask = static_cast<Task>(id);
    emit taskSelected(m_currentTask);
}

QString TaskSelectionPanel::taskName(Task task) const
{
    switch (task) {
        case VIDEO_TO_MP4: return "Convert to MP4";
        case VIDEO_TO_MKV: return "Convert to MKV";
        case VIDEO_TO_GIF: return "Convert to GIF";
        case VIDEO_TO_WEBM: return "Convert to WEBM";
        case VIDEO_COMBINE: return "Combine Videos";
        case VIDEO_ADD_AUDIO: return "Add Audio to Video";
        case VIDEO_EXTRACT_AUDIO: return "Extract Audio from Video";

        case AUDIO_TO_MP3: return "Convert to MP3";
        case AUDIO_TO_WMA: return "Convert to WMA";
        case AUDIO_TO_M4A: return "Convert to M4A";
        case AUDIO_TO_FLAC: return "Convert to FLAC";
        case AUDIO_TO_WAV: return "Convert to WAV";
        case AUDIO_COMBINE: return "Combine Audio Files";
        case AUDIO_TTS: return "Text to Speech";

        case IMAGE_TO_PNG: return "Convert to PNG";
        case IMAGE_TO_JPG: return "Convert to JPG";
        case IMAGE_TO_BMP: return "Convert to BMP";
        case IMAGE_TO_WEBP: return "Convert to WEBP";
        case IMAGE_TO_ICO: return "Convert to ICO";

        case PDF_COMBINE: return "Combine PDFs";
        case PDF_TO_IMAGE: return "PDF to Images";
        case PDF_TO_TEXT: return "PDF to Text";
        case PDF_TO_DOCX: return "PDF to DOCX";
        case PDF_TO_EXCEL: return "PDF to Excel";
        case PDF_TO_MOBI: return "PDF to MOBI";
        case PDF_TO_EPUB: return "PDF to EPUB";
        case DOCX_TO_PDF: return "DOCX to PDF";

        default: return "Unknown Task";
    }
}
