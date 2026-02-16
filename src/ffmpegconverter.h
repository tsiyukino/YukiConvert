#ifndef FFMPEGCONVERTER_H
#define FFMPEGCONVERTER_H

#include <QObject>
#include <QPixmap>
#include <QMap>
#include <QVariant>
#include <QString>
#include <QStringList>

class FFmpegConverter : public QObject
{
    Q_OBJECT

public:
    explicit FFmpegConverter(QObject *parent = nullptr);

    // Video conversion
    bool convertVideo(const QString &input, const QString &output,
                     const QString &format, const QMap<QString, QVariant> &params);

    // Audio conversion
    bool convertAudio(const QString &input, const QString &output,
                     const QString &format, const QMap<QString, QVariant> &params);

    // Video operations
    bool combineVideos(const QStringList &inputs, const QString &output,
                      const QMap<QString, QVariant> &params);
    bool addAudioToVideo(const QString &video, const QString &audio,
                        const QString &output);

    // Audio operations
    bool combineAudios(const QStringList &inputs, const QString &output);
    bool extractAudio(const QString &videoInput, const QString &audioOutput,
                     const QString &format);
    bool textToSpeech(const QString &text, const QString &output,
                     const QMap<QString, QVariant> &params);

    // Preview generation
    QPixmap generateThumbnail(const QString &videoPath);
    QPixmap generateWaveform(const QString &audioPath);

    // Utility
    bool checkFFmpegAvailable();
    bool checkTTSAvailable();

signals:
    void progress(int percent);
    void error(const QString &message);

private:
    bool executeFFmpeg(const QStringList &args, bool captureProgress = false);
    bool executeTTS(const QString &text, const QString &output);
    QString buildVideoCodecArgs(const QString &format, const QMap<QString, QVariant> &params);
    QString buildAudioCodecArgs(const QString &format, const QMap<QString, QVariant> &params);
    void parseProgress(const QString &output, const QString &duration);
};

#endif // FFMPEGCONVERTER_H
