#include "imagefile.h"

#include <utility>

#include <QFile>
#include <QImageWriter>

#include "d1pcx.h"

static QStringList withFormats(const QList<QByteArray> &qtFormats, const QStringList &ownFormats)
{
    QStringList formats = ownFormats;
    for (const QByteArray &format : qtFormats) {
        formats.append(QString::fromLatin1(format).toLower());
    }
    formats.removeDuplicates();
    formats.sort();
    return formats;
}

ImageReader::ImageReader(const QString &filePath)
    : reader(filePath)
{
    QFile file(filePath);
    if (file.open(QIODevice::ReadOnly) && D1Pcx::canRead(&file)) {
        this->isPcx = true;
        this->pcxFailed = !D1Pcx::read(&file, this->pcxImage);
    }
}

int ImageReader::imageCount() const
{
    return this->isPcx ? 1 : this->reader.imageCount();
}

QImage ImageReader::read()
{
    if (this->isPcx) {
        return std::exchange(this->pcxImage, QImage());
    }
    return this->reader.read();
}

bool ImageReader::read(QImage *image)
{
    *image = this->read();
    return !image->isNull();
}

QString ImageReader::errorString() const
{
    if (this->isPcx) {
        return this->pcxFailed ? "Invalid PCX file" : QString();
    }
    return this->reader.errorString();
}

QStringList ImageReader::supportedSuffixes()
{
    return withFormats(QImageReader::supportedImageFormats(), { "pcx" });
}

QStringList writableImageFormats()
{
    return withFormats(QImageWriter::supportedImageFormats(), { "gif", "pcx" });
}
