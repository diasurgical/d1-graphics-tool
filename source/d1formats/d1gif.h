#pragma once

#include <QImage>
#include <QList>
#include <QString>

// GIF writer (Qt only ships a GIF reader)
class D1Gif {
public:
    // Write a single image, or an endlessly looping animation if more than one image is given.
    // All images must have the same size. Pixels with an alpha below COLOR_ALPHA_LIMIT are written as transparent.
    // If the images contain more distinct colors than a GIF can hold, the excess colors are mapped to their closest match.
    static bool save(const QString &filePath, const QList<QImage> &images, int frameDelayMs = 0);
};
