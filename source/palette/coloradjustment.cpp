#include "coloradjustment.h"

#include <algorithm>
#include <cmath>

#include "palette/d1pal.h"

namespace {

double luma(double red, double green, double blue)
{
    return 0.299 * red + 0.587 * green + 0.114 * blue;
}

double luma(const QColor &color)
{
    return luma(color.red(), color.green(), color.blue());
}

QColor scaled(const QColor &color, double scale)
{
    return QColor(qRound(color.red() * scale), qRound(color.green() * scale), qRound(color.blue() * scale));
}

// The shade after the last one would be black, as in the palettes of the game, so every light level darkens the ramp by
// the same amount
void fillEvenSteps(QList<QColor> &colors, int first, int last)
{
    const QColor brightest = *std::max_element(colors.cbegin() + first, colors.cbegin() + last + 1,
        [](const QColor &a, const QColor &b) { return luma(a) < luma(b); });
    const int steps = last - first + 1;
    for (int i = 0; i < steps; i++) {
        colors[first + i] = scaled(brightest, static_cast<double>(steps - i) / steps);
    }
}

QColor shiftHue(const QColor &color, int degrees)
{
    if (degrees == 0 || color.hsvHue() < 0) {
        return color; // unchanged, or a gray
    }
    const double hue = std::fmod(color.hsvHueF() + degrees / 360.0 + 1.0, 1.0);
    return QColor::fromHsvF(hue, color.hsvSaturationF(), color.valueF()).toRgb();
}

// Move the channels away from or towards the gray of the same brightness, so the ramp still darkens evenly
QColor saturate(const QColor &color, double factor)
{
    const double gray = luma(color);
    for (const int channel : { color.red(), color.green(), color.blue() }) {
        if (channel > gray) {
            factor = std::min(factor, (255 - gray) / (channel - gray));
        } else if (channel < gray) {
            factor = std::min(factor, gray / (gray - channel));
        }
    }
    const auto adjusted = [gray, factor](int channel) { return std::clamp(qRound(gray + (channel - gray) * factor), 0, 255); };
    return QColor(adjusted(color.red()), adjusted(color.green()), adjusted(color.blue()));
}

QColor brighten(const QColor &color, double factor)
{
    const int brightest = std::max({ color.red(), color.green(), color.blue() });
    return brightest == 0 ? color : scaled(color, std::min(factor, 255.0 / brightest));
}

} // namespace

QList<QColor> ColorAdjustment::apply(const QList<QColor> &colors, int firstIndex) const
{
    QList<QColor> result = colors;
    const int count = static_cast<int>(result.size());

    if (this->evenSteps) {
        for (int i = 0; i < count;) {
            // only the part of the ramp that is in the range
            const int last = std::min(D1Pal::rampOf(firstIndex + i).second - firstIndex, count - 1);
            fillEvenSteps(result, i, last);
            i = last + 1;
        }
    }

    for (QColor &color : result) {
        color = shiftHue(color, this->hue);
        color = saturate(color, 1 + this->saturation / 100.0);
        color = brighten(color, 1 + this->brightness / 100.0);
    }
    return result;
}
