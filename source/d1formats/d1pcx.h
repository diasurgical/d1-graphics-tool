#pragma once

#include <QIODevice>
#include <QImage>
#include <QString>

#include "palette/d1pal.h"

// PCX reader/writer (the format of Diablo's UI art)
// It is also registered as a Qt image format plugin (see d1pcxplugin.cpp), so anything loading images through Qt can read PCX files.
class D1Pcx {
public:
    static bool canRead(QIODevice *device);
    // Images with a single 8 bit plane are read as Format_Indexed8, so their palette indices are preserved.
    static bool read(QIODevice *device, QImage &image);
    // Writes an 8 bit paletted PCX. If a palette is given the colors are mapped to it, with transparent pixels written as index 0.
    // Otherwise indexed images keep their color table and other images get a palette built from their own colors.
    static bool write(QIODevice *device, const QImage &image, D1Pal *pal = nullptr);
    static bool save(const QString &filePath, const QImage &image, D1Pal *pal = nullptr);
};
