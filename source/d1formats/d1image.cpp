#include "d1image.h"

#include <climits>

#include <QColor>
#include <QHash>
#include <QImage>
#include <QList>
#include <QVector>

static quint8 getPalColor(D1Pal *pal, QColor color)
{
    int res = 0;
    int best = INT_MAX;

    for (int i = 0; i < D1PAL_COLORS; i++) {
        if (i == 1 && pal->getFilePath() == D1Pal::DEFAULT_PATH) {
            i = 128; // skip indices between 1 and 127 from the default palette
        }
        QColor palColor = pal->getColor(i);
        int currR = color.red() - palColor.red();
        int currG = color.green() - palColor.green();
        int currB = color.blue() - palColor.blue();
        int curr = currR * currR + currG * currG + currB * currB;
        if (curr < best) {
            best = curr;
            res = i;
        }
    }

    return res;
}

// Whether the color table of an indexed image (e.g. a PCX) agrees with the palette for every index the image uses
static bool usesPaletteIndices(const QImage &image, D1Pal *pal)
{
    if (image.format() != QImage::Format_Indexed8) {
        return false;
    }

    bool used[D1PAL_COLORS] = {};
    for (int y = 0; y < image.height(); y++) {
        const uchar *line = image.constScanLine(y);
        for (int x = 0; x < image.width(); x++) {
            used[line[x]] = true;
        }
    }

    const QVector<QRgb> colorTable = image.colorTable();
    for (int i = 0; i < D1PAL_COLORS; i++) {
        if (!used[i]) {
            continue;
        }
        if (i >= colorTable.size()) {
            return false;
        }
        if (qAlpha(colorTable[i]) >= COLOR_ALPHA_LIMIT && (colorTable[i] | 0xFF000000) != pal->getColor(i).rgb()) {
            return false;
        }
    }
    return true;
}

bool D1ImageFrame::load(D1GfxFrame &frame, const QImage &image, D1Pal *pal)
{
    frame.width = image.width();
    frame.height = image.height();

    frame.pixels.clear();

    // keep the indices as they are, searching the palette could pick a different index for colors that appear more than once
    if (usesPaletteIndices(image, pal)) {
        const QVector<QRgb> colorTable = image.colorTable();
        for (int y = 0; y < frame.height; y++) {
            const uchar *line = image.constScanLine(y);
            QList<D1GfxPixel> pixelLine;
            for (int x = 0; x < frame.width; x++) {
                if (qAlpha(colorTable[line[x]]) < COLOR_ALPHA_LIMIT) {
                    pixelLine.append(D1GfxPixel::transparentPixel());
                } else {
                    pixelLine.append(D1GfxPixel::colorPixel(line[x]));
                }
            }
            frame.pixels.append(pixelLine);
        }
        return true;
    }

    // images usually reuse a handful of colors, so avoid searching the palette for every pixel
    QHash<QRgb, quint8> colorCache;

    for (int y = 0; y < frame.height; y++) {
        QList<D1GfxPixel> pixelLine;
        for (int x = 0; x < frame.width; x++) {
            QColor color = image.pixelColor(x, y);
            // if (color == QColor(Qt::transparent)) {
            if (color.alpha() < COLOR_ALPHA_LIMIT) {
                pixelLine.append(D1GfxPixel::transparentPixel());
            } else {
                const QRgb rgb = color.rgb();
                auto it = colorCache.constFind(rgb);
                if (it == colorCache.constEnd()) {
                    it = colorCache.insert(rgb, getPalColor(pal, color));
                }
                pixelLine.append(D1GfxPixel::colorPixel(*it));
            }
        }
        frame.pixels.append(pixelLine);
    }

    return true;
}

QImage D1ImageFrame::toIndexed(const QImage &image, D1Pal *pal)
{
    QVector<QRgb> colorTable;
    for (int i = 0; i < D1PAL_COLORS; i++) {
        colorTable.append(pal->getColor(i).rgb());
    }
    if (image.format() == QImage::Format_Indexed8 && image.colorTable() == colorTable) {
        // already indexed with the palette (e.g. D1Gfx::getFrameIndexedImage)
        return image;
    }

    const QImage source = image.convertToFormat(QImage::Format_ARGB32);
    QImage result(source.width(), source.height(), QImage::Format_Indexed8);
    if (result.isNull()) {
        return result;
    }

    result.setColorTable(colorTable);
    result.setDotsPerMeterX(source.dotsPerMeterX());
    result.setDotsPerMeterY(source.dotsPerMeterY());

    QHash<QRgb, quint8> colorCache;
    for (int y = 0; y < source.height(); y++) {
        const QRgb *src = reinterpret_cast<const QRgb *>(source.constScanLine(y));
        uchar *dst = result.scanLine(y);
        for (int x = 0; x < source.width(); x++) {
            if (qAlpha(src[x]) < COLOR_ALPHA_LIMIT) {
                dst[x] = 0;
                continue;
            }
            const QRgb rgb = src[x] | 0xFF000000;
            auto it = colorCache.constFind(rgb);
            if (it == colorCache.constEnd()) {
                it = colorCache.insert(rgb, getPalColor(pal, QColor(rgb)));
            }
            dst[x] = *it;
        }
    }

    return result;
}
