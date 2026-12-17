#pragma once

#include <QImage>
#include <QImageReader>
#include <QString>
#include <QStringList>

// Reads the images of a file like QImageReader, but also PCX files, which Qt has no support for
class ImageReader {
public:
    explicit ImageReader(const QString &filePath);

    int imageCount() const;
    // The next image of the file, a null image if there are no more or it can not be read
    QImage read();
    bool read(QImage *image);
    QString errorString() const;

    // Lower case file extensions of the images that can be read
    static QStringList supportedSuffixes();

private:
    QImageReader reader;
    bool isPcx = false;
    bool pcxFailed = false;
    QImage pcxImage;
};

// Lower case names of the image formats that can be written, PCX and GIF are not written by Qt but by D1Pcx and D1Gif
QStringList writableImageFormats();
