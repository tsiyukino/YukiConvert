#include "documentconverter.h"
#include <QProcess>
#include <QDebug>
#include <QFileInfo>
#include <QDir>
#include <QPainter>
#include <QTemporaryFile>
#include <QFile>

#ifdef QT_PDF_LIB
#include <QPdfDocument>
#include <QPdfPageRenderer>
#endif

DocumentConverter::DocumentConverter(QObject *parent)
    : QObject(parent)
{
}

bool DocumentConverter::checkPdftkAvailable()
{
    QProcess process;
    process.start("pdftk", QStringList() << "--version");
    process.waitForFinished(3000);
    return process.exitCode() == 0;
}

bool DocumentConverter::checkPandocAvailable()
{
    QProcess process;
    process.start("pandoc", QStringList() << "--version");
    process.waitForFinished(3000);
    return process.exitCode() == 0;
}

bool DocumentConverter::checkLibreOfficeAvailable()
{
    // Try different LibreOffice executable names
    QStringList names = {"soffice", "libreoffice", "loffice"};
    for (const QString &name : names) {
        QProcess process;
        process.start(name, QStringList() << "--version");
        process.waitForFinished(3000);
        if (process.exitCode() == 0) {
            return true;
        }
    }
    return false;
}

bool DocumentConverter::executeCommand(const QString &program, const QStringList &args)
{
    QProcess process;
    process.setProgram(program);
    process.setArguments(args);
    process.start();

    if (!process.waitForStarted()) {
        emit error(QString("Failed to start %1").arg(program));
        return false;
    }

    process.waitForFinished(-1); // Wait indefinitely

    if (process.exitCode() != 0) {
        QString errorMsg = process.readAllStandardError();
        emit error(QString("%1 error: %2").arg(program, errorMsg));
        return false;
    }

    return true;
}

bool DocumentConverter::executePdftk(const QStringList &args)
{
    return executeCommand("pdftk", args);
}

bool DocumentConverter::executePandoc(const QStringList &args)
{
    return executeCommand("pandoc", args);
}

bool DocumentConverter::executeLibreOffice(const QStringList &args)
{
    // Try different executable names
    QStringList names = {"soffice", "libreoffice", "loffice"};
    for (const QString &name : names) {
        QProcess process;
        process.start(name, args);
        process.waitForFinished(3000);
        if (process.state() == QProcess::NotRunning) {
            // Started successfully
            process.waitForFinished(-1);
            if (process.exitCode() == 0) {
                return true;
            }
        }
    }

    emit error("LibreOffice conversion failed");
    return false;
}

bool DocumentConverter::combinePDFs(const QStringList &inputs, const QString &output)
{
    QStringList args = inputs;
    args << "cat" << "output" << output;
    return executePdftk(args);
}

bool DocumentConverter::pdfToImage(const QString &input, const QString &outputDir,
                                  const QMap<QString, QVariant> &params)
{
    // Use pdftoppm for conversion
    QStringList args;

    // Format
    QString format = params.value("format", "png").toString().toLower();
    if (format == "png") {
        args << "-png";
    } else if (format == "jpg" || format == "jpeg") {
        args << "-jpeg";
    } else {
        args << "-png";
    }

    // DPI
    int dpi = params.value("dpi", 300).toInt();
    args << "-r" << QString::number(dpi);

    // Page range
    QString pageRange = params.value("pageRange", "all").toString();
    if (pageRange != "all") {
        if (pageRange == "first") {
            args << "-f" << "1" << "-l" << "1";
        } else {
            // Custom range like "1-5"
            QStringList parts = pageRange.split("-");
            if (parts.size() == 2) {
                args << "-f" << parts[0] << "-l" << parts[1];
            }
        }
    }

    // Input and output
    args << input;

    QString outputBase = QFileInfo(input).baseName();
    QString outputPath = QDir(outputDir).filePath(outputBase);
    args << outputPath;

    return executeCommand("pdftoppm", args);
}

bool DocumentConverter::pdfToText(const QString &input, const QString &output)
{
    QStringList args;
    args << input << output;
    return executeCommand("pdftotext", args);
}

bool DocumentConverter::pdfToDocx(const QString &input, const QString &output)
{
    QStringList args;
    args << input << "-o" << output;
    return executePandoc(args);
}

bool DocumentConverter::pdfToExcel(const QString &input, const QString &output)
{
    // Use pandoc to convert PDF to CSV, then LibreOffice to convert to Excel
    QTemporaryFile tempCsv;
    if (!tempCsv.open()) {
        emit error("Failed to create temporary file");
        return false;
    }
    QString tempCsvPath = tempCsv.fileName() + ".csv";
    tempCsv.close();

    // PDF -> CSV via pdftotext then custom parsing
    // This is a simplified approach - real implementation would need table extraction
    QStringList args;
    args << input << "-o" << tempCsvPath;
    if (!executePandoc(args)) {
        return false;
    }

    // CSV -> Excel via LibreOffice
    QStringList loArgs;
    loArgs << "--headless" << "--convert-to" << "xlsx" << "--outdir"
           << QFileInfo(output).absolutePath() << tempCsvPath;

    bool result = executeLibreOffice(loArgs);
    QFile::remove(tempCsvPath);
    return result;
}

bool DocumentConverter::pdfToMobi(const QString &input, const QString &output)
{
    // Use calibre's ebook-convert
    QStringList args;
    args << input << output;
    return executeCommand("ebook-convert", args);
}

bool DocumentConverter::pdfToEpub(const QString &input, const QString &output)
{
    QStringList args;
    args << input << "-o" << output;
    return executePandoc(args);
}

bool DocumentConverter::docxToPdf(const QString &input, const QString &output)
{
    QStringList args;
    args << "--headless" << "--convert-to" << "pdf"
         << "--outdir" << QFileInfo(output).absolutePath()
         << input;

    if (!executeLibreOffice(args)) {
        return false;
    }

    // LibreOffice creates output in the same directory with same basename
    QString generatedPdf = QFileInfo(output).absolutePath() + "/" +
                          QFileInfo(input).baseName() + ".pdf";

    // Rename if needed
    if (generatedPdf != output) {
        QFile::remove(output); // Remove if exists
        return QFile::rename(generatedPdf, output);
    }

    return true;
}

QPixmap DocumentConverter::generatePreview(const QString &pdfPath)
{
#ifdef QT_PDF_LIB
    QPdfDocument doc;
    if (doc.load(pdfPath) != QPdfDocument::Error::None) {
        return QPixmap();
    }

    if (doc.pageCount() == 0) {
        return QPixmap();
    }

    // Render first page
    QSizeF pageSize = doc.pagePointSize(0);
    qreal scale = 200.0 / pageSize.width(); // Scale to 200px width
    QSize renderSize = (pageSize * scale).toSize();

    QImage image = doc.render(0, renderSize);
    return QPixmap::fromImage(image);
#else
    // Fallback: create a placeholder pixmap
    Q_UNUSED(pdfPath);
    QPixmap placeholder(200, 280);
    placeholder.fill(Qt::lightGray);
    QPainter painter(&placeholder);
    painter.setPen(Qt::black);
    painter.drawText(placeholder.rect(), Qt::AlignCenter, "PDF\nPreview\nN/A");
    return placeholder;
#endif
}
