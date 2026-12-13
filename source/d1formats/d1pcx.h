#pragma once

#include <QIODevice>
#include <QImage>
#include <QString>

#include "palette/d1pal.h"

class D1Gfx;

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

    // Opens a PCX as a graphic. The palette indices of the file are kept as they are, so the frames show correctly with the
    // palette of the PCX (D1Pal can load it from the file), and pixels with the color key (pure green) are transparent.
    // A font (fontNN?.pcx next to fontNN.bin, or any PCX next to a font .bin of the same name) is split into its glyphs,
    // cropped to their widths in the .bin, otherwise the image is a single frame.
    // Images without a palette are mapped to the palette of the graphic.
    static bool load(D1Gfx &gfx, const QString &filePath);
    // Whether the frames can be written as a PCX
    static bool canSave(D1Gfx &gfx);
    // Writes the frames stacked vertically with the palette of the graphic, narrower frames are padded to the widest one.
    // Transparent pixels get the color key if the palette has one. Frames of the same height are saved as the glyphs of a
    // font, with the .bin of their widths next to the PCX (fontNN.bin for fontNN?.pcx, otherwise <name>.bin).
    static bool save(D1Gfx &gfx, const QString &filePath);

private:
    static bool saveFontMetrics(const D1Gfx &gfx, const QString &filePath);
};
