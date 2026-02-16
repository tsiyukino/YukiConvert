#include "ffmpegconverter.h"
#include <QProcess>
#include <QDebug>
#include <QFileInfo>
#include <QFile>
#include <QImage>
#include <QPainter>
#include <QTemporaryFile>
#include <QTextStream>
#include <QRegularExpression>

FFmpegConverter::FFmpegConverter(QObject *parent)
    : QObject(parent)
{
}

bool FFmpegConverter::checkFFmpegAvailable()
{
    QProcess process;
    process.start("ffmpeg", QStringList() << "-version");
    process.waitForFinished(3000);
    return process.exitCode() == 0;
}

bool FFmpegConverter::checkTTSAvailable()
{
    QProcess process;
    process.start("espeak", QStringList() << "--version");
    process.waitForFinished(3000);
    if (process.exitCode() == 0) return true;

    // Try piper-tts
    process.start("piper", QStringList() << "--version");
    process.waitForFinished(3000);
    return process.exitCode() == 0;
}

bool FFmpegConverter::executeFFmpeg(const QStringList &args, bool captureProgress)
{
    QProcess process;
    process.setProgram("ffmpeg");
    process.setArguments(args);

    if (captureProgress) {
        process.setProcessChannelMode(QProcess::MergedChannels);
    }

    process.start();

    if (!process.waitForStarted()) {
        emit error("Failed to start FFmpeg");
        return false;
    }

    QString output;
    while (process.state() != QProcess::NotRunning) {
        process.waitForReadyRead(100);
        if (captureProgress) {
            output += process.readAll();
            // Parse progress from FFmpeg output
            // FFmpeg outputs: time=00:00:10.00 bitrate=...
            QRegularExpression timeRegex("time=(\\d+):(\\d+):(\\d+\\.\\d+)");
            QRegularExpressionMatch match = timeRegex.match(output);
            if (match.hasMatch()) {
                // Could calculate percentage if we knew duration
                // For now just emit periodic updates
                emit progress(50); // Placeholder
            }
        }
    }

    if (process.exitCode() != 0) {
        QString errorMsg = process.readAllStandardError();
        emit error("FFmpeg error: " + errorMsg);
        return false;
    }

    return true;
}

QString FFmpegConverter::buildVideoCodecArgs(const QString &format, const QMap<QString, QVariant> &params)
{
    QString codec;

    if (format == "mp4") {
        QString codecChoice = params.value("videoCodec", "H.264").toString();
        if (codecChoice.contains("H.264")) {
            codec = "libx264";
        } else if (codecChoice.contains("H.265")) {
            codec = "libx265";
        } else if (codecChoice.contains("VP9")) {
            codec = "libvpx-vp9";
        } else {
            codec = "libx264";
        }
    } else if (format == "mkv") {
        codec = "libx264";
    } else if (format == "webm") {
        codec = "libvpx-vp9";
    } else if (format == "gif") {
        codec = "gif";
    } else {
        codec = "libx264";
    }

    return codec;
}

QString FFmpegConverter::buildAudioCodecArgs(const QString &format, const QMap<QString, QVariant> &params)
{
    QString codec;

    if (format == "mp3") {
        codec = "libmp3lame";
    } else if (format == "m4a") {
        codec = "aac";
    } else if (format == "flac") {
        codec = "flac";
    } else if (format == "wav") {
        codec = "pcm_s16le";
    } else if (format == "wma") {
        codec = "wmav2";
    } else {
        codec = "aac";
    }

    return codec;
}

bool FFmpegConverter::convertVideo(const QString &input, const QString &output,
                                  const QString &format, const QMap<QString, QVariant> &params)
{
    QStringList args;
    args << "-i" << input;
    args << "-y"; // Overwrite output file

    // Video codec
    QString vcodec = buildVideoCodecArgs(format, params);
    args << "-vcodec" << vcodec;

    // Bitrate
    if (params.contains("videoBitrate")) {
        args << "-b:v" << QString("%1k").arg(params["videoBitrate"].toInt());
    }

    // Resolution
    if (params.contains("resolution")) {
        QString res = params["resolution"].toString();
        if (!res.isEmpty() && res != "Original") {
            args << "-s" << res;
        }
    }

    // FPS
    if (params.contains("fps")) {
        int fps = params["fps"].toInt();
        if (fps > 0) {
            args << "-r" << QString::number(fps);
        }
    }

    // Audio codec
    if (params.contains("audioCodec")) {
        QString acodec = params["audioCodec"].toString();
        if (acodec == "none" || acodec == "No audio") {
            args << "-an"; // Remove audio
        } else {
            args << "-acodec" << buildAudioCodecArgs(acodec, params);
        }
    } else {
        args << "-acodec" << "aac"; // Default audio codec
    }

    args << output;

    return executeFFmpeg(args, true);
}

bool FFmpegConverter::convertAudio(const QString &input, const QString &output,
                                  const QString &format, const QMap<QString, QVariant> &params)
{
    QStringList args;
    args << "-i" << input;
    args << "-y";

    // Audio codec
    QString codec = buildAudioCodecArgs(format, params);
    args << "-acodec" << codec;

    // Bitrate
    if (params.contains("audioBitrate")) {
        args << "-b:a" << QString("%1k").arg(params["audioBitrate"].toInt());
    }

    // Sample rate
    if (params.contains("sampleRate")) {
        args << "-ar" << QString::number(params["sampleRate"].toInt());
    }

    // Channels
    if (params.contains("channels")) {
        QString channels = params["channels"].toString();
        if (channels == "mono") {
            args << "-ac" << "1";
        } else if (channels == "stereo") {
            args << "-ac" << "2";
        }
    }

    // Quality (for VBR formats like MP3)
    if (params.contains("quality") && format == "mp3") {
        args << "-q:a" << QString::number(params["quality"].toInt());
    }

    args << output;

    return executeFFmpeg(args, true);
}

bool FFmpegConverter::combineVideos(const QStringList &inputs, const QString &output,
                                   const QMap<QString, QVariant> &params)
{
    // Create a temporary file list
    QTemporaryFile listFile;
    if (!listFile.open()) {
        emit error("Failed to create temporary file list");
        return false;
    }

    // Write file list for concat demuxer
    QTextStream stream(&listFile);
    for (const QString &input : inputs) {
        stream << "file '" << input << "'\n";
    }
    listFile.flush();

    QStringList args;
    args << "-f" << "concat";
    args << "-safe" << "0";
    args << "-i" << listFile.fileName();
    args << "-y";

    // Use codec from params or copy
    if (params.value("reEncode", false).toBool()) {
        QString vcodec = buildVideoCodecArgs("mp4", params);
        args << "-vcodec" << vcodec;
        args << "-acodec" << "aac";
    } else {
        args << "-c" << "copy"; // Fast stream copy
    }

    args << output;

    bool result = executeFFmpeg(args, true);
    listFile.close();
    return result;
}

bool FFmpegConverter::addAudioToVideo(const QString &video, const QString &audio,
                                     const QString &output)
{
    QStringList args;
    args << "-i" << video;
    args << "-i" << audio;
    args << "-y";
    args << "-c:v" << "copy"; // Copy video stream
    args << "-c:a" << "aac";  // Re-encode audio
    args << "-map" << "0:v:0"; // First video stream from first input
    args << "-map" << "1:a:0"; // First audio stream from second input
    args << output;

    return executeFFmpeg(args, true);
}

bool FFmpegConverter::combineAudios(const QStringList &inputs, const QString &output)
{
    // Create temporary file list
    QTemporaryFile listFile;
    if (!listFile.open()) {
        emit error("Failed to create temporary file list");
        return false;
    }

    QTextStream stream(&listFile);
    for (const QString &input : inputs) {
        stream << "file '" << input << "'\n";
    }
    listFile.flush();

    QStringList args;
    args << "-f" << "concat";
    args << "-safe" << "0";
    args << "-i" << listFile.fileName();
    args << "-y";
    args << "-c" << "copy"; // Copy codec
    args << output;

    bool result = executeFFmpeg(args, true);
    listFile.close();
    return result;
}

bool FFmpegConverter::extractAudio(const QString &videoInput, const QString &audioOutput,
                                  const QString &format)
{
    QStringList args;
    args << "-i" << videoInput;
    args << "-y";
    args << "-vn"; // No video
    args << "-acodec" << buildAudioCodecArgs(format, QMap<QString, QVariant>());
    args << audioOutput;

    return executeFFmpeg(args, true);
}

bool FFmpegConverter::executeTTS(const QString &text, const QString &output)
{
    // Try espeak first
    QProcess process;
    process.start("espeak", QStringList() << "-w" << output << text);
    process.waitForFinished();

    if (process.exitCode() == 0) {
        return true;
    }

    // Try piper if espeak failed
    process.start("piper", QStringList() << "--output_file" << output);
    process.write(text.toUtf8());
    process.closeWriteChannel();
    process.waitForFinished();

    if (process.exitCode() != 0) {
        emit error("TTS failed: No TTS engine available");
        return false;
    }

    return true;
}

bool FFmpegConverter::textToSpeech(const QString &text, const QString &output,
                                  const QMap<QString, QVariant> &params)
{
    // Generate temporary WAV file with TTS
    QTemporaryFile tempWav;
    tempWav.setAutoRemove(false);
    if (!tempWav.open()) {
        emit error("Failed to create temporary file");
        return false;
    }
    QString tempWavPath = tempWav.fileName() + ".wav";
    tempWav.close();

    if (!executeTTS(text, tempWavPath)) {
        return false;
    }

    // Convert to desired format if not WAV
    QString ext = QFileInfo(output).suffix().toLower();
    if (ext != "wav") {
        QStringList args;
        args << "-i" << tempWavPath;
        args << "-y";
        args << "-acodec" << buildAudioCodecArgs(ext, params);
        args << output;

        bool result = executeFFmpeg(args, false);
        QFile::remove(tempWavPath);
        return result;
    } else {
        // Just rename temp file
        return QFile::rename(tempWavPath, output);
    }
}

QPixmap FFmpegConverter::generateThumbnail(const QString &videoPath)
{
    // Generate thumbnail at 1 second mark
    QTemporaryFile tempImage;
    tempImage.setAutoRemove(false);
    if (!tempImage.open()) {
        return QPixmap();
    }
    QString tempImagePath = tempImage.fileName() + ".png";
    tempImage.close();

    QStringList args;
    args << "-i" << videoPath;
    args << "-ss" << "00:00:01";
    args << "-vframes" << "1";
    args << "-y";
    args << tempImagePath;

    if (executeFFmpeg(args, false)) {
        QPixmap thumbnail(tempImagePath);
        QFile::remove(tempImagePath);
        return thumbnail;
    }

    return QPixmap();
}

QPixmap FFmpegConverter::generateWaveform(const QString &audioPath)
{
    // Generate waveform visualization using FFmpeg
    QTemporaryFile tempImage;
    tempImage.setAutoRemove(false);
    if (!tempImage.open()) {
        return QPixmap();
    }
    QString tempImagePath = tempImage.fileName() + ".png";
    tempImage.close();

    QStringList args;
    args << "-i" << audioPath;
    args << "-filter_complex" << "showwavespic=s=640x120:colors=0x4CAF50";
    args << "-frames:v" << "1";
    args << "-y";
    args << tempImagePath;

    if (executeFFmpeg(args, false)) {
        QPixmap waveform(tempImagePath);
        QFile::remove(tempImagePath);
        return waveform;
    }

    // Fallback: create simple placeholder
    QPixmap fallback(640, 120);
    fallback.fill(Qt::transparent);
    QPainter painter(&fallback);
    painter.setPen(Qt::gray);
    painter.drawText(fallback.rect(), Qt::AlignCenter, "Audio File");
    return fallback;
}
