#include "imageconverter.h"
#include <QSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QImageWriter>

ImageConverter::ImageConverter(QObject *parent)
    : QObject(parent)
{
}

bool ImageConverter::convertImage(const QPixmap &image, const QString &outputPath,
                            const QString &format, const QMap<QString, QWidget*> &settings)
{
    QImage img = image.toImage();
    QImageWriter writer(outputPath);
    writer.setFormat(format.toUpper().toUtf8());

    if (format == "jpg" || format == "jpeg") {
        int quality = getQuality(settings);
        writer.setQuality(quality);

        if (settings.contains("progressive")) {
            QCheckBox *progressiveCheck = qobject_cast<QCheckBox*>(settings["progressive"]);
            if (progressiveCheck && progressiveCheck->isChecked()) {
                writer.setProgressiveScanWrite(true);
            }
        }
    }
    else if (format == "png") {
        int compression = getCompression(settings);
        writer.setCompression(compression);
    }
    else if (format == "webp") {
        int quality = getQuality(settings);
        writer.setQuality(quality);
    }

    return writer.write(img);
}

int ImageConverter::getQuality(const QMap<QString, QWidget*> &settings)
{
    if (settings.contains("quality")) {
        QSpinBox *qualitySpinBox = qobject_cast<QSpinBox*>(settings["quality"]);
        if (qualitySpinBox) {
            return qualitySpinBox->value();
        }
    }
    return 90;
}

int ImageConverter::getCompression(const QMap<QString, QWidget*> &settings)
{
    if (settings.contains("compression")) {
        QSpinBox *compressionSpinBox = qobject_cast<QSpinBox*>(settings["compression"]);
        if (compressionSpinBox) {
            return compressionSpinBox->value();
        }
    }
    return 6;
}
