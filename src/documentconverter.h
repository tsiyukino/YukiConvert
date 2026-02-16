#ifndef DOCUMENTCONVERTER_H
#define DOCUMENTCONVERTER_H

#include <QObject>
#include <QPixmap>
#include <QMap>
#include <QVariant>
#include <QString>
#include <QStringList>

class DocumentConverter : public QObject
{
    Q_OBJECT

public:
    explicit DocumentConverter(QObject *parent = nullptr);

    // PDF operations
    bool combinePDFs(const QStringList &inputs, const QString &output);
    bool pdfToImage(const QString &input, const QString &outputDir,
                   const QMap<QString, QVariant> &params);
    bool pdfToText(const QString &input, const QString &output);
    bool pdfToDocx(const QString &input, const QString &output);
    bool pdfToExcel(const QString &input, const QString &output);
    bool pdfToMobi(const QString &input, const QString &output);
    bool pdfToEpub(const QString &input, const QString &output);

    // Document conversion
    bool docxToPdf(const QString &input, const QString &output);

    // Preview
    QPixmap generatePreview(const QString &pdfPath);

    // Utility
    bool checkPdftkAvailable();
    bool checkPandocAvailable();
    bool checkLibreOfficeAvailable();

signals:
    void progress(int percent);
    void error(const QString &message);

private:
    bool executePdftk(const QStringList &args);
    bool executePandoc(const QStringList &args);
    bool executeLibreOffice(const QStringList &args);
    bool executeCommand(const QString &program, const QStringList &args);
};

#endif // DOCUMENTCONVERTER_H
