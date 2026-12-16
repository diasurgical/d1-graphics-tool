#pragma once

#include <QColor>
#include <QFile>
#include <QImage>
#include <QList>
#include <QObject>
#include <QString>

#include <utility>

#define D1PAL_COLORS 256
#define D1PAL_COLOR_BITS 8
#define D1PAL_SIZE_BYTES 768
// The light level at which everything is black, the darkest of the 16 of the game (0 is fully lit)
#define D1PAL_DARKEST_LIGHT 15

enum class D1PAL_TYPE {
    REGULAR,
    JASC
};

enum class D1PAL_CYCLE_TYPE {
    CAVES,
    HELL,
    CRYPT,
    NEST,
};

class D1Pal : public QObject {
    Q_OBJECT

public:
    static constexpr const char *DEFAULT_PATH = ":/default.pal";
    static constexpr const char *DEFAULT_NAME = "_default.pal";

    D1Pal() = default;
    ~D1Pal() override = default;

    virtual bool load(QString);
    virtual bool save(QString);

    [[nodiscard]] virtual bool isModified() const;
    void setModified(bool modified);

    virtual QString getFilePath();

    [[nodiscard]] virtual QString getDefaultPath() const;
    [[nodiscard]] virtual QString getDefaultName() const;

    QColor getColor(quint8);
    // The color as shown while the colors cycle (see cycleColors), otherwise the same as getColor
    QColor getDisplayColor(quint8);
    // The color as the game draws it at a light level (0-15) on a level of the type, also while the colors cycle
    QColor getLitColor(quint8 index, D1PAL_CYCLE_TYPE type, int lightLevel) const;
    void setColor(quint8, QColor);
    // The first and last color of the ramp of shades the game darkens the color along. The black at 0 and the white at
    // 255 are not part of a ramp, they are on their own.
    static std::pair<int, int> rampOf(quint8 index);
    // Whether the color only fills an entry without a color of its own (the level colors of the built-in palette), so
    // the colors of images must not be matched to it
    [[nodiscard]] bool isFiller(quint8 index) const;
    void setFiller(quint8 index, bool filler);

    // A palette as an image: 16x16 pixels, one per color, row by row. Images of a multiple of that size (e.g. 256x256)
    // are read from the middle of each cell, so they can be scaled up for editing.
    QImage toImage() const;
    // The 256 colors of an image made by toImage(), false if it has the wrong size
    static bool colorsFromImage(const QImage &image, QList<QColor> &colors);
    // Whether the file is an image (as opposed to a PAL, JASC or PCX palette)
    static bool isImagePath(const QString &filePath);

    // Stop cycling the colors
    void resetColors();
    // Cycle the colors as the game does on a level of the type, by one game tick
    void cycleColors(D1PAL_CYCLE_TYPE type);

private:
    void loadRegularPalette(QFile &file);
    bool loadJascPalette(QFile &file);
    bool loadPcxPalette(QFile &file);
    bool loadImagePalette(const QString &filePath);
    bool savePcxPalette(const QString &filePath);
    quint8 cycledIndex(quint8 index) const;

private:
    QString palFilePath;
    bool modified;
    QColor colors[D1PAL_COLORS];
    bool fillers[D1PAL_COLORS] = {};
    bool cycling = false;
    D1PAL_CYCLE_TYPE cycleType = D1PAL_CYCLE_TYPE::CAVES;
    unsigned cycleTicks = 0;
};
