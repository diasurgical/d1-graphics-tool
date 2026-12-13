#include "d1image.h"

#include <climits>

#include <QColor>
#include <QHash>
#include <QImage>
#include <QList>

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

bool D1ImageFrame::load(D1GfxFrame &frame, const QImage &image, D1Pal *pal)
{
    frame.width = image.width();
    frame.height = image.height();

    frame.pixels.clear();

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
