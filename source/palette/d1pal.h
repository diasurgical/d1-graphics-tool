#pragma once

#include <QColor>
#include <QFile>
#include <QImage>
#include <QList>
#include <QObject>
#include <QString>

#define D1PAL_COLORS 256
#define D1PAL_COLOR_BITS 8
#define D1PAL_SIZE_BYTES 768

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

    virtual QString getFilePath();

    [[nodiscard]] virtual QString getDefaultPath() const;
    [[nodiscard]] virtual QString getDefaultName() const;

    QColor getColor(quint8);
    void setColor(quint8, QColor);

    // A palette as an image: 16x16 pixels, one per color, row by row. Images of a multiple of that size (e.g. 256x256)
    // are read from the middle of each cell, so they can be scaled up for editing.
    QImage toImage() const;
    // The 256 colors of an image made by toImage(), false if it has the wrong size
    static bool colorsFromImage(const QImage &image, QList<QColor> &colors);
    // Whether the file is an image (as opposed to a PAL, JASC or PCX palette)
    static bool isImagePath(const QString &filePath);

    void resetColors();
    void cycleColors(D1PAL_CYCLE_TYPE type);

private:
    void loadRegularPalette(QFile &file);
    bool loadJascPalette(QFile &file);
    bool loadPcxPalette(QFile &file);
    bool loadImagePalette(const QString &filePath);
    bool savePcxPalette(const QString &filePath);

private:
    QString palFilePath;
    bool modified;
    QColor colors[D1PAL_COLORS];
    quint8 currentCycleCounter = 3;
    // buffer to store the original colors in case of color cycling
    QColor origCyclePalette[32];
};
