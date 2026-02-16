#include "mainwindow.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDir>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_ffmpegConverter(new FFmpegConverter(this))
    , m_documentConverter(new DocumentConverter(this))
    , m_imageConverter(new ImageConverter(this))
    , m_conversionQueue(new ConversionQueue(this))
    , m_currentTask(TaskSelectionPanel::VIDEO_TO_MP4)
{
    setupUI();
    applyDarkTheme();
    checkDependencies();

    // Set default output directory
    m_outputDir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    m_outputDirEdit->setText(m_outputDir);

    // Connect signals
    connect(m_taskSelectionPanel, &TaskSelectionPanel::taskSelected,
            this, &MainWindow::onTaskSelected);
    connect(m_fileQueuePanel, &FileQueuePanel::filesDropped,
            this, &MainWindow::onFilesDropped);
    connect(m_fileQueuePanel, &FileQueuePanel::queueChanged,
            this, &MainWindow::onQueueChanged);

    connect(m_addFilesButton, &QPushButton::clicked,
            this, &MainWindow::onAddFilesClicked);
    connect(m_browseOutputButton, &QPushButton::clicked,
            this, &MainWindow::onBrowseOutputDirClicked);
    connect(m_removeButton, &QPushButton::clicked,
            this, &MainWindow::onRemoveClicked);
    connect(m_clearButton, &QPushButton::clicked,
            this, &MainWindow::onClearClicked);
    connect(m_stopButton, &QPushButton::clicked,
            this, &MainWindow::onStopClicked);
    connect(m_startButton, &QPushButton::clicked,
            this, &MainWindow::onStartClicked);

    connect(m_conversionQueue, &ConversionQueue::progress,
            this, &MainWindow::onConversionProgress);
    connect(m_conversionQueue, &ConversionQueue::itemCompleted,
            this, &MainWindow::onItemCompleted);
    connect(m_conversionQueue, &ConversionQueue::conversionFinished,
            this, &MainWindow::onConversionFinished);

    // Initialize parameters panel
    updateParametersPanel();
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUI()
{
    setWindowTitle("YukiConvert - Multimedia Converter");
    setWindowIcon(QIcon(":/icon.ico"));
    resize(1400, 800);
    setMinimumSize(1200, 700);

    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // Toolbar
    m_toolbarWidget = new QWidget();
    m_toolbarWidget->setObjectName("toolbar");
    m_toolbarWidget->setFixedHeight(60);
    QHBoxLayout *toolbarLayout = new QHBoxLayout(m_toolbarWidget);
    toolbarLayout->setContentsMargins(16, 8, 16, 8);
    toolbarLayout->setSpacing(12);

    // Current task label
    m_currentTaskLabel = new QLabel("Task: Convert to MP4");
    m_currentTaskLabel->setStyleSheet("font-weight: bold; font-size: 14px;");
    toolbarLayout->addWidget(m_currentTaskLabel);

    toolbarLayout->addStretch();

    // Output directory selector
    QLabel *outputLabel = new QLabel("Output:");
    m_outputDirEdit = new QLineEdit();
    m_outputDirEdit->setReadOnly(true);
    m_outputDirEdit->setMinimumWidth(250);
    m_browseOutputButton = new QPushButton("Browse");
    m_browseOutputButton->setFixedWidth(80);

    toolbarLayout->addWidget(outputLabel);
    toolbarLayout->addWidget(m_outputDirEdit);
    toolbarLayout->addWidget(m_browseOutputButton);

    toolbarLayout->addSpacing(12);

    // Add Files button
    m_addFilesButton = new QPushButton("Add Files");
    m_addFilesButton->setFixedWidth(100);
    toolbarLayout->addWidget(m_addFilesButton);

    // Control buttons
    m_removeButton = new QPushButton("Remove");
    m_removeButton->setFixedWidth(80);
    toolbarLayout->addWidget(m_removeButton);

    m_clearButton = new QPushButton("Clear");
    m_clearButton->setFixedWidth(80);
    toolbarLayout->addWidget(m_clearButton);

    m_stopButton = new QPushButton("Stop");
    m_stopButton->setFixedWidth(80);
    m_stopButton->setEnabled(false);
    toolbarLayout->addWidget(m_stopButton);

    m_startButton = new QPushButton("Start");
    m_startButton->setFixedWidth(100);
    m_startButton->setObjectName("startButton");
    toolbarLayout->addWidget(m_startButton);

    // Progress label
    m_progressLabel = new QLabel("0 / 0");
    m_progressLabel->setStyleSheet("color: #888;");
    toolbarLayout->addWidget(m_progressLabel);

    mainLayout->addWidget(m_toolbarWidget);

    // Main content area (3-panel layout)
    QWidget *contentWidget = new QWidget();
    QHBoxLayout *contentLayout = new QHBoxLayout(contentWidget);
    contentLayout->setSpacing(0);
    contentLayout->setContentsMargins(0, 0, 0, 0);

    // Left panel: Task selection
    m_taskSelectionPanel = new TaskSelectionPanel();
    contentLayout->addWidget(m_taskSelectionPanel);

    // Middle panel: File queue
    m_fileQueuePanel = new FileQueuePanel();
    contentLayout->addWidget(m_fileQueuePanel, 1);

    // Right panel: Parameters
    QWidget *parametersPanel = new QWidget();
    parametersPanel->setObjectName("parametersPanel");
    parametersPanel->setMinimumWidth(300);
    parametersPanel->setMaximumWidth(340);

    QVBoxLayout *parametersPanelLayout = new QVBoxLayout(parametersPanel);
    parametersPanelLayout->setContentsMargins(20, 20, 20, 20);
    parametersPanelLayout->setSpacing(16);

    QLabel *parametersTitle = new QLabel("Parameters");
    parametersTitle->setStyleSheet("font-size: 15px; font-weight: 600; color: #e8e8e8;");
    parametersPanelLayout->addWidget(parametersTitle);

    m_parametersScrollArea = new QScrollArea();
    m_parametersScrollArea->setWidgetResizable(true);
    m_parametersScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_parametersScrollArea->setFrameShape(QFrame::NoFrame);

    m_parametersWidget = new QWidget();
    m_parametersWidget->setObjectName("parametersContent");
    m_parametersLayout = new QVBoxLayout(m_parametersWidget);
    m_parametersLayout->setSpacing(16);
    m_parametersLayout->setContentsMargins(0, 0, 8, 0);
    m_parametersLayout->addStretch();

    m_parametersScrollArea->setWidget(m_parametersWidget);
    parametersPanelLayout->addWidget(m_parametersScrollArea, 1);

    contentLayout->addWidget(parametersPanel);

    mainLayout->addWidget(contentWidget, 1);
}

void MainWindow::applyDarkTheme()
{
    QString darkTheme = R"(
        * {
            background-color: #1a1a1a;
            color: #e8e8e8;
            font-family: 'Segoe UI', system-ui, sans-serif;
        }

        QMainWindow {
            background-color: #1a1a1a;
        }

        QWidget#toolbar {
            background-color: #252525;
            border-bottom: 1px solid #3a3a3a;
        }

        QWidget#parametersPanel {
            background-color: #252525;
            border-left: 1px solid #3a3a3a;
        }

        QWidget#parametersContent {
            background-color: transparent;
        }

        QLineEdit {
            background-color: #2a2a2a;
            border: 1px solid #404040;
            border-radius: 6px;
            padding: 6px 10px;
            color: #e8e8e8;
            font-size: 13px;
        }

        QLineEdit:hover {
            border: 1px solid #505050;
        }

        QLineEdit:focus {
            border: 1px solid #0078d4;
        }

        QComboBox {
            background-color: #2a2a2a;
            border: 1px solid #404040;
            border-radius: 6px;
            padding: 4px 8px 4px 10px;
            color: #e8e8e8;
            font-size: 13px;
        }

        QComboBox:hover {
            border: 1px solid #505050;
            background-color: #303030;
        }

        QComboBox:focus {
            border: 1px solid #0078d4;
        }

        QComboBox::drop-down {
            border: none;
            width: 24px;
        }

        QComboBox QAbstractItemView {
            background-color: #2a2a2a;
            border: 1px solid #404040;
            border-radius: 8px;
            selection-background-color: #0078d4;
            selection-color: #ffffff;
            outline: none;
            padding: 4px;
        }

        QComboBox QAbstractItemView::item {
            padding: 6px 10px;
            border-radius: 4px;
            min-height: 24px;
        }

        QComboBox QAbstractItemView::item:hover {
            background-color: #353535;
        }

        QPushButton {
            background-color: #0078d4;
            border: none;
            border-radius: 6px;
            color: #ffffff;
            font-size: 13px;
            font-weight: 600;
            padding: 8px 16px;
        }

        QPushButton:hover {
            background-color: #1a86e0;
        }

        QPushButton:pressed {
            background-color: #006cbe;
        }

        QPushButton:disabled {
            background-color: #333333;
            color: #666666;
        }

        QPushButton#startButton {
            background-color: #4CAF50;
        }

        QPushButton#startButton:hover {
            background-color: #5CBF60;
        }

        QPushButton#startButton:pressed {
            background-color: #3D9E42;
        }

        QLabel {
            background-color: transparent;
            border: none;
        }

        QListWidget {
            background-color: #1e1e1e;
            border: none;
            outline: none;
        }

        QListWidget::item {
            padding: 8px;
            border-bottom: 1px solid #2a2a2a;
        }

        QListWidget::item:selected {
            background-color: #0078d4;
        }

        QListWidget::item:hover {
            background-color: #2a2a2a;
        }

        QScrollArea {
            border: none;
            background-color: transparent;
        }

        QScrollBar:vertical {
            background-color: transparent;
            width: 8px;
            margin: 0px;
        }

        QScrollBar::handle:vertical {
            background-color: #404040;
            border-radius: 4px;
            min-height: 30px;
        }

        QScrollBar::handle:vertical:hover {
            background-color: #4a4a4a;
        }

        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }

        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            background: none;
        }

        QTabWidget::pane {
            border: none;
            background-color: #1e1e1e;
        }

        QTabBar::tab {
            background-color: #252525;
            color: #888;
            padding: 8px 16px;
            border: none;
        }

        QTabBar::tab:selected {
            background-color: #1e1e1e;
            color: #e8e8e8;
        }

        QTabBar::tab:hover {
            background-color: #2a2a2a;
        }

        QSpinBox, QDoubleSpinBox {
            background-color: #2a2a2a;
            border: 1px solid #404040;
            border-radius: 6px;
            padding: 6px 8px;
            color: #e8e8e8;
            font-size: 13px;
            min-height: 28px;
        }

        QSpinBox:hover, QDoubleSpinBox:hover {
            border: 1px solid #505050;
        }

        QSpinBox:focus, QDoubleSpinBox:focus {
            border: 1px solid #0078d4;
        }

        QCheckBox {
            spacing: 8px;
            color: #e8e8e8;
            background-color: transparent;
            font-size: 13px;
        }

        QCheckBox::indicator {
            width: 18px;
            height: 18px;
            border-radius: 4px;
            border: 1.5px solid #505050;
            background-color: #2a2a2a;
        }

        QCheckBox::indicator:hover {
            border: 1.5px solid #606060;
            background-color: #303030;
        }

        QCheckBox::indicator:checked {
            background-color: #0078d4;
            border: 1.5px solid #0078d4;
        }

        QCheckBox::indicator:checked:hover {
            background-color: #1a86e0;
            border: 1.5px solid #1a86e0;
        }

        QGroupBox {
            background-color: transparent;
            border: 1px solid #353535;
            border-radius: 8px;
            margin-top: 8px;
            padding-top: 12px;
            font-weight: 600;
            font-size: 13px;
            color: #c0c0c0;
        }

        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 8px;
            left: 8px;
        }
    )";

    setStyleSheet(darkTheme);
}

void MainWindow::checkDependencies()
{
    m_availableTools["ffmpeg"] = m_ffmpegConverter->checkFFmpegAvailable();
    m_availableTools["tts"] = m_ffmpegConverter->checkTTSAvailable();
    m_availableTools["pdftk"] = m_documentConverter->checkPdftkAvailable();
    m_availableTools["pandoc"] = m_documentConverter->checkPandocAvailable();
    m_availableTools["libreoffice"] = m_documentConverter->checkLibreOfficeAvailable();

    // Show warning if critical tools missing
    QStringList missing;
    if (!m_availableTools["ffmpeg"]) missing << "FFmpeg (for video/audio)";
    if (!m_availableTools["pdftk"]) missing << "pdftk (for PDF operations)";

    if (!missing.isEmpty()) {
        QString message = "Some conversion tools are not available:\n\n" + missing.join("\n") +
                         "\n\nPlease install these tools to enable all features.";
        QMessageBox::warning(this, "Missing Dependencies", message);
    }
}

void MainWindow::onTaskSelected(TaskSelectionPanel::Task task)
{
    m_currentTask = task;
    m_currentTaskLabel->setText("Task: " + m_taskSelectionPanel->taskName(task));
    updateParametersPanel();
}

void MainWindow::onFilesDropped(const QStringList &paths)
{
    m_fileQueuePanel->addFiles(paths, m_currentTask);
}

void MainWindow::onAddFilesClicked()
{
    QString filter = "All Files (*)";
    QStringList filePaths = QFileDialog::getOpenFileNames(this, "Select Files", "", filter);

    if (!filePaths.isEmpty()) {
        m_fileQueuePanel->addFiles(filePaths, m_currentTask);
    }
}

void MainWindow::onBrowseOutputDirClicked()
{
    QString dir = QFileDialog::getExistingDirectory(this, "Select Output Directory", m_outputDir);
    if (!dir.isEmpty()) {
        m_outputDir = dir;
        m_outputDirEdit->setText(m_outputDir);
    }
}

void MainWindow::onRemoveClicked()
{
    m_fileQueuePanel->removeSelected();
}

void MainWindow::onClearClicked()
{
    m_fileQueuePanel->clearAll();
}

void MainWindow::onStopClicked()
{
    m_conversionQueue->stopConversion();
}

void MainWindow::onStartClicked()
{
    QList<QueueItem> queue = m_fileQueuePanel->getQueue();
    if (queue.isEmpty()) {
        QMessageBox::warning(this, "No Files", "Please add files to the queue first.");
        return;
    }

    // Gather global parameters from settings widgets
    QMap<QString, QVariant> params;
    for (auto it = m_settingWidgets.begin(); it != m_settingWidgets.end(); ++it) {
        if (auto *spinBox = qobject_cast<QSpinBox*>(it.value())) {
            params[it.key()] = spinBox->value();
        } else if (auto *doubleSpinBox = qobject_cast<QDoubleSpinBox*>(it.value())) {
            params[it.key()] = doubleSpinBox->value();
        } else if (auto *checkBox = qobject_cast<QCheckBox*>(it.value())) {
            params[it.key()] = checkBox->isChecked();
        } else if (auto *comboBox = qobject_cast<QComboBox*>(it.value())) {
            params[it.key()] = comboBox->currentText();
        } else if (auto *lineEdit = qobject_cast<QLineEdit*>(it.value())) {
            params[it.key()] = lineEdit->text();
        }
    }

    // Disable controls during conversion
    m_startButton->setEnabled(false);
    m_stopButton->setEnabled(true);
    m_addFilesButton->setEnabled(false);

    m_conversionQueue->startConversion(queue, m_outputDir, params);
}

void MainWindow::onQueueChanged()
{
    int count = m_fileQueuePanel->getQueue().size();
    m_progressLabel->setText(QString("0 / %1").arg(count));
    m_startButton->setEnabled(count > 0);
}

void MainWindow::onConversionProgress(int current, int total)
{
    m_progressLabel->setText(QString("%1 / %2").arg(current).arg(total));
}

void MainWindow::onItemCompleted(int index, bool success, const QString &outputPath, const QString &error)
{
    QueueItem::Status status = success ? QueueItem::COMPLETED : QueueItem::FAILED;
    m_fileQueuePanel->updateItemStatus(index, status, outputPath);
}

void MainWindow::onConversionFinished()
{
    // Re-enable controls
    m_startButton->setEnabled(true);
    m_stopButton->setEnabled(false);
    m_addFilesButton->setEnabled(true);

    QMessageBox::information(this, "Conversion Complete", "All conversions have been processed.");
}

void MainWindow::updateParametersPanel()
{
    // Clear existing widgets
    while (QLayoutItem *item = m_parametersLayout->takeAt(0)) {
        if (QWidget *widget = item->widget()) {
            widget->deleteLater();
        }
        delete item;
    }
    m_settingWidgets.clear();

    // Build UI based on current task
    switch (m_currentTask) {
        case TaskSelectionPanel::VIDEO_TO_MP4:
        case TaskSelectionPanel::VIDEO_TO_MKV:
        case TaskSelectionPanel::VIDEO_TO_WEBM:
        case TaskSelectionPanel::VIDEO_TO_GIF:
        {
            QGroupBox *codecGroup = new QGroupBox("Video Codec");
            QVBoxLayout *codecLayout = new QVBoxLayout(codecGroup);

            QComboBox *codecCombo = new QComboBox();
            codecCombo->addItems({"H.264 (Best compatibility)", "H.265 (Smaller size)", "VP9"});
            m_settingWidgets["videoCodec"] = codecCombo;
            codecLayout->addWidget(codecCombo);

            m_parametersLayout->addWidget(codecGroup);

            QGroupBox *qualityGroup = new QGroupBox("Quality Settings");
            QVBoxLayout *qualityLayout = new QVBoxLayout(qualityGroup);

            QLabel *bitrateLabel = new QLabel("Video Bitrate");
            QSpinBox *bitrateSpinBox = new QSpinBox();
            bitrateSpinBox->setRange(500, 50000);
            bitrateSpinBox->setValue(5000);
            bitrateSpinBox->setSuffix(" kbps");
            m_settingWidgets["videoBitrate"] = bitrateSpinBox;
            qualityLayout->addWidget(bitrateLabel);
            qualityLayout->addWidget(bitrateSpinBox);

            QLabel *fpsLabel = new QLabel("Frame Rate");
            QSpinBox *fpsSpinBox = new QSpinBox();
            fpsSpinBox->setRange(15, 120);
            fpsSpinBox->setValue(30);
            fpsSpinBox->setSuffix(" fps");
            m_settingWidgets["fps"] = fpsSpinBox;
            qualityLayout->addWidget(fpsLabel);
            qualityLayout->addWidget(fpsSpinBox);

            m_parametersLayout->addWidget(qualityGroup);

            QGroupBox *audioGroup = new QGroupBox("Audio");
            QVBoxLayout *audioLayout = new QVBoxLayout(audioGroup);

            QComboBox *audioCodecCombo = new QComboBox();
            audioCodecCombo->addItems({"AAC", "Opus", "No audio"});
            m_settingWidgets["audioCodec"] = audioCodecCombo;
            audioLayout->addWidget(audioCodecCombo);

            m_parametersLayout->addWidget(audioGroup);
            break;
        }

        case TaskSelectionPanel::AUDIO_TO_MP3:
        case TaskSelectionPanel::AUDIO_TO_M4A:
        case TaskSelectionPanel::AUDIO_TO_FLAC:
        case TaskSelectionPanel::AUDIO_TO_WAV:
        case TaskSelectionPanel::AUDIO_TO_WMA:
        {
            QGroupBox *qualityGroup = new QGroupBox("Audio Quality");
            QVBoxLayout *qualityLayout = new QVBoxLayout(qualityGroup);

            QLabel *bitrateLabel = new QLabel("Bitrate");
            QSpinBox *bitrateSpinBox = new QSpinBox();
            bitrateSpinBox->setRange(64, 320);
            bitrateSpinBox->setValue(192);
            bitrateSpinBox->setSuffix(" kbps");
            m_settingWidgets["audioBitrate"] = bitrateSpinBox;
            qualityLayout->addWidget(bitrateLabel);
            qualityLayout->addWidget(bitrateSpinBox);

            QLabel *sampleRateLabel = new QLabel("Sample Rate");
            QComboBox *sampleRateCombo = new QComboBox();
            sampleRateCombo->addItems({"44100 Hz", "48000 Hz"});
            m_settingWidgets["sampleRate"] = sampleRateCombo;
            qualityLayout->addWidget(sampleRateLabel);
            qualityLayout->addWidget(sampleRateCombo);

            QLabel *channelsLabel = new QLabel("Channels");
            QComboBox *channelsCombo = new QComboBox();
            channelsCombo->addItems({"Mono", "Stereo"});
            channelsCombo->setCurrentIndex(1);
            m_settingWidgets["channels"] = channelsCombo;
            qualityLayout->addWidget(channelsLabel);
            qualityLayout->addWidget(channelsCombo);

            m_parametersLayout->addWidget(qualityGroup);
            break;
        }

        case TaskSelectionPanel::IMAGE_TO_PNG:
        case TaskSelectionPanel::IMAGE_TO_JPG:
        case TaskSelectionPanel::IMAGE_TO_BMP:
        case TaskSelectionPanel::IMAGE_TO_WEBP:
        case TaskSelectionPanel::IMAGE_TO_ICO:
        {
            QGroupBox *qualityGroup = new QGroupBox("Image Quality");
            QVBoxLayout *qualityLayout = new QVBoxLayout(qualityGroup);

            if (m_currentTask == TaskSelectionPanel::IMAGE_TO_JPG ||
                m_currentTask == TaskSelectionPanel::IMAGE_TO_WEBP) {
                QLabel *qualityLabel = new QLabel("Quality");
                QSpinBox *qualitySpinBox = new QSpinBox();
                qualitySpinBox->setRange(1, 100);
                qualitySpinBox->setValue(90);
                qualitySpinBox->setSuffix("%");
                m_settingWidgets["quality"] = qualitySpinBox;
                qualityLayout->addWidget(qualityLabel);
                qualityLayout->addWidget(qualitySpinBox);
            }

            if (m_currentTask == TaskSelectionPanel::IMAGE_TO_PNG) {
                QLabel *compressionLabel = new QLabel("Compression");
                QSpinBox *compressionSpinBox = new QSpinBox();
                compressionSpinBox->setRange(0, 9);
                compressionSpinBox->setValue(6);
                m_settingWidgets["compression"] = compressionSpinBox;
                qualityLayout->addWidget(compressionLabel);
                qualityLayout->addWidget(compressionSpinBox);
            }

            m_parametersLayout->addWidget(qualityGroup);

            QGroupBox *dimensionsGroup = new QGroupBox("Dimensions");
            QVBoxLayout *dimensionsLayout = new QVBoxLayout(dimensionsGroup);

            QLabel *widthLabel = new QLabel("Width");
            QSpinBox *widthSpinBox = new QSpinBox();
            widthSpinBox->setRange(1, 8192);
            widthSpinBox->setValue(512);
            widthSpinBox->setSuffix(" px");
            m_settingWidgets["width"] = widthSpinBox;
            dimensionsLayout->addWidget(widthLabel);
            dimensionsLayout->addWidget(widthSpinBox);

            QLabel *heightLabel = new QLabel("Height");
            QSpinBox *heightSpinBox = new QSpinBox();
            heightSpinBox->setRange(1, 8192);
            heightSpinBox->setValue(512);
            heightSpinBox->setSuffix(" px");
            m_settingWidgets["height"] = heightSpinBox;
            dimensionsLayout->addWidget(heightLabel);
            dimensionsLayout->addWidget(heightSpinBox);

            QCheckBox *keepAspectCheck = new QCheckBox("Maintain aspect ratio");
            keepAspectCheck->setChecked(true);
            m_settingWidgets["keepAspect"] = keepAspectCheck;
            dimensionsLayout->addWidget(keepAspectCheck);

            m_parametersLayout->addWidget(dimensionsGroup);
            break;
        }

        case TaskSelectionPanel::PDF_TO_IMAGE:
        {
            QGroupBox *formatGroup = new QGroupBox("Output Format");
            QVBoxLayout *formatLayout = new QVBoxLayout(formatGroup);

            QComboBox *formatCombo = new QComboBox();
            formatCombo->addItems({"PNG", "JPG"});
            m_settingWidgets["format"] = formatCombo;
            formatLayout->addWidget(formatCombo);

            QLabel *dpiLabel = new QLabel("DPI");
            QSpinBox *dpiSpinBox = new QSpinBox();
            dpiSpinBox->setRange(72, 600);
            dpiSpinBox->setValue(300);
            m_settingWidgets["dpi"] = dpiSpinBox;
            formatLayout->addWidget(dpiLabel);
            formatLayout->addWidget(dpiSpinBox);

            QLabel *pageRangeLabel = new QLabel("Page Range");
            QComboBox *pageRangeCombo = new QComboBox();
            pageRangeCombo->addItems({"All pages", "First page only", "Custom range"});
            m_settingWidgets["pageRange"] = pageRangeCombo;
            formatLayout->addWidget(pageRangeLabel);
            formatLayout->addWidget(pageRangeCombo);

            m_parametersLayout->addWidget(formatGroup);
            break;
        }

        default:
            // No specific settings for this task
            QLabel *noSettingsLabel = new QLabel("No additional settings for this task.");
            noSettingsLabel->setStyleSheet("color: #888;");
            m_parametersLayout->addWidget(noSettingsLabel);
            break;
    }

    m_parametersLayout->addStretch();
}
