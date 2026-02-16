#ifndef CONVERTER_H
#define CONVERTER_H

#include <QObject>
#include <QPixmap>
#include <QMap>
#include <QWidget>

class Converter : public QObject
{
    Q_OBJECT

public:
    explicit Converter(QObject *parent = nullptr);

    bool convertImage(const QPixmap &image, const QString &outputPath,
                     const QString &format, const QMap<QString, QWidget*> &settings);

private:
    int getQuality(const QMap<QString, QWidget*> &settings);
    int getCompression(const QMap<QString, QWidget*> &settings);
};

#endif // CONVERTER_H
