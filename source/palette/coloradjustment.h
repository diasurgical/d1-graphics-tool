#pragma once

#include <QColor>
#include <QList>

// A change to the colors of a palette, each color keeps its place in its ramp
struct ColorAdjustment {
    int hue = 0;        // degrees, -180 to 180
    int saturation = 0; // percent, -100 (gray) to 100
    int brightness = 0; // percent, -100 (black) to 100
    // First replace the colors of each ramp with even steps from its brightest color to black
    bool evenSteps = false;

    /**
     * @brief Adjusts a range of colors
     *
     * Black stays black and white keeps its hue and saturation, whatever the settings. Colors that would become too
     * bright or saturated stop at the limit instead of changing their hue.
     *
     * @param colors the colors of the range
     * @param firstIndex the palette index of the first color, to tell the ramps apart
     * @return the adjusted colors
     */
    [[nodiscard]] QList<QColor> apply(const QList<QColor> &colors, int firstIndex) const;
};
