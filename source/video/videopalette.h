#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include <QImage>

#include "smackerencoder.h"

namespace Smacker {

// The colors of the frames that share a palette
class ColorHistogram {
public:
    ColorHistogram();

    void add(const QImage &image);
    void clear();

    // The palette that fits the colors best. Color 0 is black, for the borders around the video.
    Palette makePalette() const;

private:
    // the pixels of each color with 6 bits per channel
    std::vector<uint32_t> counts;
};

/**
 * Maps images to the colors of a palette. With dithering the colors in between are made of a fixed pattern of pixels,
 * so the parts of the picture that don't move stay the same from one frame to the next, which keeps the video small.
 */
class ColorMapper {
public:
    explicit ColorMapper(bool dither);

    void setPalette(const Palette &palette);
    // The color indices of an image in Format_RGB32
    std::vector<uint8_t> map(const QImage &image);

private:
    static constexpr int PATTERN_SIZE = 4;
    static constexpr int PATTERN_PIXELS = PATTERN_SIZE * PATTERN_SIZE;

    uint8_t nearest(int red, int green, int blue);
    const uint8_t *pattern(QRgb color);

    bool dither;
    Palette palette {};
    // the closest color for each color with 6 bits per channel, filled in when needed
    std::vector<uint8_t> nearestColors;
    // the pattern for each color with 7 bits per channel, filled in when needed
    std::vector<uint8_t> patterns;
};

} // namespace Smacker
