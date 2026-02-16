#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QComboBox>
#include <QLabel>
#include <QScrollArea>
#include <QPushButton>
#include <QSpinBox>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QLineEdit>
#include "imageconverter.h"
#include "ffmpegconverter.h"
#include "documentconverter.h"
#include "conversionqueue.h"
#include "taskselection.h"
#include "filequeue.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onTaskSelected(TaskSelectionPanel::Task task);
    void onFilesDropped(const QStringList &paths);
    void onAddFilesClicked();
    void onBrowseOutputDirClicked();
    void onRemoveClicked();
    void onClearClicked();
    void onStopClicked();
    void onStartClicked();
    void onQueueChanged();
    void onConversionProgress(int current, int total);
    void onItemCompleted(int index, bool success, const QString &outputPath, const QString &error);
    void onConversionFinished();

private:
    void setupUI();
    void applyDarkTheme();
    void updateParametersPanel();
    void checkDependencies();

    // UI Components
    TaskSelectionPanel *m_taskSelectionPanel;
    FileQueuePanel *m_fileQueuePanel;

    // Toolbar
    QWidget *m_toolbarWidget;
    QLineEdit *m_outputDirEdit;
    QPushButton *m_browseOutputButton;
    QPushButton *m_addFilesButton;
    QPushButton *m_removeButton;
    QPushButton *m_clearButton;
    QPushButton *m_stopButton;
    QPushButton *m_startButton;
    QLabel *m_progressLabel;
    QLabel *m_currentTaskLabel;

    // Parameters panel (right side)
    QScrollArea *m_parametersScrollArea;
    QWidget *m_parametersWidget;
    QVBoxLayout *m_parametersLayout;
    QMap<QString, QWidget*> m_settingWidgets;

    // Backend
    ConversionQueue *m_conversionQueue;
    FFmpegConverter *m_ffmpegConverter;
    DocumentConverter *m_documentConverter;
    ImageConverter *m_imageConverter;

    // State
    TaskSelectionPanel::Task m_currentTask;
    QString m_outputDir;
    QMap<QString, bool> m_availableTools;
};

#endif // MAINWINDOW_H
