#include "videopalette.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace Smacker {

namespace {

constexpr int HISTOGRAM_SIZE = 64 * 64 * 64;
// Never a valid index, as the encoder does not use the last color
constexpr uint8_t UNKNOWN = 0xFF;

constexpr int colorKey(int red, int green, int blue)
{
    return (red << 12) | (green << 6) | blue;
}

struct WeightedColor {
    std::array<float, 3> color;
    float weight;
};

// A range of the colors that becomes one color of the palette
struct Box {
    size_t begin;
    size_t end;
    std::array<float, 3> mean;
    int axis;
    // the squared error along the axis it varies most
    double error;
};

Box makeBox(const std::vector<WeightedColor> &colors, size_t begin, size_t end)
{
    double weight = 0;
    std::array<double, 3> sum {};
    std::array<double, 3> squares {};
    for (size_t i = begin; i < end; i++) {
        weight += colors[i].weight;
        for (int c = 0; c < 3; c++) {
            sum[c] += static_cast<double>(colors[i].weight) * colors[i].color[c];
            squares[c] += static_cast<double>(colors[i].weight) * colors[i].color[c] * colors[i].color[c];
        }
    }
    Box box { begin, end, {}, 0, -1 };
    for (int c = 0; c < 3; c++) {
        box.mean[c] = static_cast<float>(sum[c] / weight);
        const double error = squares[c] - sum[c] * sum[c] / weight;
        if (error > box.error) {
            box.error = error;
            box.axis = c;
        }
    }
    if (end - begin == 1) {
        box.error = 0;
    }
    return box;
}

float squaredDistance(const std::array<float, 3> &a, const std::array<float, 3> &b)
{
    const float red = a[0] - b[0];
    const float green = a[1] - b[1];
    const float blue = a[2] - b[2];
    return red * red + green * green + blue * blue;
}

// The 6 bit channel with the perceived value closest to value
uint8_t closestChannel(float value)
{
    const std::array<int, 64> &perceived = perceivedValues();
    int best = 0;
    for (int i = 1; i < 64; i++) {
        if (std::abs(static_cast<float>(perceived[i]) - value) < std::abs(static_cast<float>(perceived[best]) - value)) {
            best = i;
        }
    }
    return static_cast<uint8_t>(best);
}

// Pick count colors: split the colors where they vary most, then move the results to the middle of the colors that are
// closest to them
std::vector<std::array<float, 3>> reduceColors(std::vector<WeightedColor> &colors, size_t count)
{
    std::vector<Box> boxes = { makeBox(colors, 0, colors.size()) };
    while (boxes.size() < count) {
        const auto largest = std::max_element(boxes.begin(), boxes.end(), [](const Box &a, const Box &b) { return a.error < b.error; });
        if (largest->error <= 0) {
            break;
        }
        const Box box = *largest;
        const auto middle = std::partition(colors.begin() + box.begin, colors.begin() + box.end, [&box](const WeightedColor &color) {
            return color.color[box.axis] < box.mean[box.axis];
        });
        const size_t split = middle - colors.begin();
        if (split == box.begin || split == box.end) {
            largest->error = 0;
            continue;
        }
        *largest = makeBox(colors, box.begin, split);
        boxes.push_back(makeBox(colors, split, box.end));
    }

    std::vector<std::array<float, 3>> centers;
    for (const Box &box : boxes) {
        centers.push_back(box.mean);
    }
    constexpr int ROUNDS = 6;
    for (int round = 0; round < ROUNDS; round++) {
        std::vector<std::array<double, 4>> sums(centers.size());
        for (const WeightedColor &color : colors) {
            size_t best = 0;
            float bestDistance = std::numeric_limits<float>::max();
            for (size_t i = 0; i < centers.size(); i++) {
                const float distance = squaredDistance(color.color, centers[i]);
                if (distance < bestDistance) {
                    bestDistance = distance;
                    best = i;
                }
            }
            for (int c = 0; c < 3; c++) {
                sums[best][c] += static_cast<double>(color.weight) * color.color[c];
            }
            sums[best][3] += color.weight;
        }
        for (size_t i = 0; i < centers.size(); i++) {
            if (sums[i][3] > 0) {
                for (int c = 0; c < 3; c++) {
                    centers[i][c] = static_cast<float>(sums[i][c] / sums[i][3]);
                }
            }
        }
    }
    return centers;
}

} // namespace

ColorHistogram::ColorHistogram()
    : counts(HISTOGRAM_SIZE)
{
}

void ColorHistogram::add(const QImage &image)
{
    for (int y = 0; y < image.height(); y++) {
        const QRgb *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); x++) {
            this->counts[colorKey(qRed(line[x]) >> 2, qGreen(line[x]) >> 2, qBlue(line[x]) >> 2)]++;
        }
    }
}

void ColorHistogram::clear()
{
    std::fill(this->counts.begin(), this->counts.end(), 0);
}

Palette ColorHistogram::makePalette() const
{
    const std::array<int, 64> &perceived = perceivedValues();
    std::vector<WeightedColor> colors;
    // black is always in the palette
    for (int key = 1; key < HISTOGRAM_SIZE; key++) {
        if (this->counts[key] != 0) {
            // the large areas would take most of the palette otherwise, leaving too few colors for small details
            const float weight = std::pow(static_cast<float>(this->counts[key]), 0.6F);
            colors.push_back({ { static_cast<float>(perceived[key >> 12]), static_cast<float>(perceived[(key >> 6) & 0x3F]), static_cast<float>(perceived[key & 0x3F]) }, weight });
        }
    }

    std::vector<Color> result;
    if (!colors.empty()) {
        for (const std::array<float, 3> &center : reduceColors(colors, MAX_COLORS - 1)) {
            Color color;
            for (int c = 0; c < 3; c++) {
                color[c] = closestChannel(center[c]);
            }
            result.push_back(color);
        }
        std::sort(result.begin(), result.end());
        result.erase(std::unique(result.begin(), result.end()), result.end());
    }

    Palette palette {};
    std::copy(result.begin(), result.end(), palette.begin() + 1);
    return palette;
}

ColorMapper::ColorMapper(bool dither)
    : dither(dither)
    , nearestColors(HISTOGRAM_SIZE)
{
    if (dither) {
        this->patterns.resize(static_cast<size_t>(128 * 128 * 128) * PATTERN_PIXELS);
    }
}

void ColorMapper::setPalette(const Palette &newPalette)
{
    this->palette = newPalette;
    std::fill(this->nearestColors.begin(), this->nearestColors.end(), UNKNOWN);
    for (size_t i = 0; i < this->patterns.size(); i += PATTERN_PIXELS) {
        this->patterns[i] = UNKNOWN;
    }
}

uint8_t ColorMapper::nearest(int red, int green, int blue)
{
    uint8_t &result = this->nearestColors[colorKey(red >> 2, green >> 2, blue >> 2)];
    if (result == UNKNOWN) {
        const std::array<int, 64> &perceived = perceivedValues();
        red = perceived[red >> 2];
        green = perceived[green >> 2];
        blue = perceived[blue >> 2];
        int bestDistance = std::numeric_limits<int>::max();
        for (int i = 0; i < MAX_COLORS; i++) {
            const int redDifference = red - perceived[this->palette[i][0]];
            const int greenDifference = green - perceived[this->palette[i][1]];
            const int blueDifference = blue - perceived[this->palette[i][2]];
            const int distance = redDifference * redDifference + greenDifference * greenDifference + blueDifference * blueDifference;
            if (distance < bestDistance) {
                bestDistance = distance;
                result = static_cast<uint8_t>(i);
            }
        }
    }
    return result;
}

// The colors of the pixels of a pattern whose average is close to color, after Thomas Knoll's pattern dithering
const uint8_t *ColorMapper::pattern(QRgb color)
{
    const size_t key = (static_cast<size_t>(qRed(color) >> 1) << 14) | (static_cast<size_t>(qGreen(color) >> 1) << 7) | static_cast<size_t>(qBlue(color) >> 1);
    uint8_t *result = &this->patterns[key * PATTERN_PIXELS];
    if (result[0] != UNKNOWN) {
        return result;
    }

    // 7 bits to 8
    const auto expand = [](int value) { return (value & 0xFE) | (value >> 7); };
    const std::array<int, 3> wanted = { expand(qRed(color)), expand(qGreen(color)), expand(qBlue(color)) };
    std::array<int, 3> error {};
    std::array<uint8_t, PATTERN_PIXELS> candidates;
    for (uint8_t &candidate : candidates) {
        std::array<int, 3> attempt;
        for (int c = 0; c < 3; c++) {
            // correcting only a part of the error keeps colors out of the pattern that are far from the wanted one
            attempt[c] = std::clamp(wanted[c] + error[c] / 2, 0, 255);
        }
        candidate = this->nearest(attempt[0], attempt[1], attempt[2]);
        for (int c = 0; c < 3; c++) {
            error[c] += wanted[c] - channelValue(this->palette[candidate][c]);
        }
    }
    const auto brightness = [this](uint8_t index) {
        return this->palette[index][0] * 299 + this->palette[index][1] * 587 + this->palette[index][2] * 114;
    };
    std::sort(candidates.begin(), candidates.end(), [&brightness](uint8_t a, uint8_t b) {
        return std::make_pair(brightness(a), a) < std::make_pair(brightness(b), b);
    });

    constexpr std::array<uint8_t, PATTERN_PIXELS> BAYER = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    for (int i = 0; i < PATTERN_PIXELS; i++) {
        result[i] = candidates[BAYER[i]];
    }
    return result;
}

std::vector<uint8_t> ColorMapper::map(const QImage &image)
{
    std::vector<uint8_t> pixels(static_cast<size_t>(image.width()) * image.height());
    uint8_t *out = pixels.data();
    for (int y = 0; y < image.height(); y++) {
        const QRgb *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); x++) {
            if (this->dither) {
                *out++ = this->pattern(line[x])[y % PATTERN_SIZE * PATTERN_SIZE + x % PATTERN_SIZE];
            } else {
                *out++ = this->nearest(qRed(line[x]), qGreen(line[x]), qBlue(line[x]));
            }
        }
    }
    return pixels;
}

} // namespace Smacker
