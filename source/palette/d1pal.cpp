#include "d1pal.h"

#include <algorithm>
#include <iterator>

#include <QDataStream>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QTextStream>

#include "d1formats/d1pcx.h"

static bool isPcxPath(const QString &filePath)
{
    return QFileInfo(filePath).suffix().compare("pcx", Qt::CaseInsensitive) == 0;
}

bool D1Pal::isImagePath(const QString &filePath)
{
    const QString suffix = QFileInfo(filePath).suffix().toLower();
    return suffix != "pal" && suffix != "pcx" && QImageReader::supportedImageFormats().contains(suffix.toLatin1());
}

bool D1Pal::load(QString filePath)
{
    if (isImagePath(filePath)) {
        if (!this->loadImagePalette(filePath)) {
            return false;
        }
        this->palFilePath = filePath;
        std::fill(std::begin(this->fillers), std::end(this->fillers), false);
        this->modified = false;
        return true;
    }

    QFile file = QFile(filePath);

    if (!file.open(QIODevice::ReadOnly))
        return false;

    if (isPcxPath(filePath)) {
        if (!this->loadPcxPalette(file)) {
            return false;
        }
    } else if (file.size() == D1PAL_SIZE_BYTES) {
        this->loadRegularPalette(file);
    } else if (!this->loadJascPalette(file)) {
        return false;
    }

    this->palFilePath = filePath;
    for (int i = 0; i < D1PAL_COLORS; i++) {
        this->fillers[i] = filePath == DEFAULT_PATH && i >= 1 && i < 128;
    }
    this->modified = false;
    return true;
}

void D1Pal::loadRegularPalette(QFile &file)
{
    QDataStream in(&file);

    for (int i = 0; i < D1PAL_COLORS; i++) {
        quint8 red;
        in >> red;

        quint8 green;
        in >> green;

        quint8 blue;
        in >> blue;

        this->colors[i] = QColor(red, green, blue);
    }
}

// The palette embedded in an 8 bit PCX
bool D1Pal::loadPcxPalette(QFile &file)
{
    QImage image;
    if (!D1Pcx::read(&file, image) || image.format() != QImage::Format_Indexed8) {
        return false;
    }

    const QVector<QRgb> colorTable = image.colorTable();
    for (int i = 0; i < D1PAL_COLORS; i++) {
        this->colors[i] = i < colorTable.size() ? QColor(colorTable[i]) : QColor(0, 0, 0);
    }
    return true;
}

bool D1Pal::loadImagePalette(const QString &filePath)
{
    QList<QColor> colors;
    if (!colorsFromImage(QImage(filePath), colors)) {
        return false;
    }
    for (int i = 0; i < D1PAL_COLORS; i++) {
        this->colors[i] = colors[i];
    }
    return true;
}

QImage D1Pal::toImage() const
{
    QImage image(16, 16, QImage::Format_RGB32);
    for (int i = 0; i < D1PAL_COLORS; i++) {
        image.setPixel(i % 16, i / 16, this->colors[i].rgb());
    }
    return image;
}

bool D1Pal::colorsFromImage(const QImage &image, QList<QColor> &colors)
{
    if (image.isNull() || image.width() != image.height() || image.width() % 16 != 0) {
        return false;
    }
    const int cell = image.width() / 16;
    colors.clear();
    for (int i = 0; i < D1PAL_COLORS; i++) {
        colors.append(QColor(image.pixel((i % 16) * cell + cell / 2, (i / 16) * cell + cell / 2) | 0xFF000000));
    }
    return true;
}

// Replace the palette embedded in an existing PCX, keeping its pixels
bool D1Pal::savePcxPalette(const QString &filePath)
{
    QImage image;
    {
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly) || !D1Pcx::read(&file, image) || image.format() != QImage::Format_Indexed8) {
            return false;
        }
    }

    QVector<QRgb> colorTable;
    for (int i = 0; i < D1PAL_COLORS; i++) {
        colorTable.append(this->colors[i].rgb());
    }
    image.setColorTable(colorTable);
    return D1Pcx::save(filePath, image);
}

bool D1Pal::loadJascPalette(QFile &file)
{
    QTextStream txt(&file);
    QString line;
    QStringList lineParts;
    quint16 lineNumber = 0;

    while (!txt.atEnd()) {
        line = txt.readLine();
        lineNumber++;

        if (lineNumber == 1 && line != "JASC-PAL")
            return false;
        if (lineNumber == 3 && line != "256")
            return false;

        if (lineNumber <= 3)
            continue;
        if (lineNumber > 256 + 3)
            continue;

        lineParts = line.split(" ");
        if (lineParts.size() != 3) {
            return false;
        }

        quint8 red = lineParts[0].toInt();
        quint8 green = lineParts[1].toInt();
        quint8 blue = lineParts[2].toInt();
        // assert(D1PAL_COLORS == 256);
        this->colors[lineNumber - 4] = QColor(red, green, blue);
    }

    return lineNumber >= D1PAL_COLORS + 3;
}

bool D1Pal::save(QString filePath)
{
    if (isPcxPath(filePath)) {
        if (!this->savePcxPalette(filePath)) {
            return false;
        }
        if (this->palFilePath == filePath) {
            this->modified = false;
        }
        return true;
    }
    if (isImagePath(filePath)) {
        if (!this->toImage().save(filePath)) {
            return false;
        }
        if (this->palFilePath == filePath) {
            this->modified = false;
        }
        return true;
    }

    QFile file = QFile(filePath);

    if (!file.open(QIODevice::WriteOnly))
        return false;

    QDataStream out(&file);
    for (int i = 0; i < D1PAL_COLORS; i++) {
        QColor color = this->colors[i];
        quint8 byteToWrite;

        byteToWrite = color.red();
        out << byteToWrite;

        byteToWrite = color.green();
        out << byteToWrite;

        byteToWrite = color.blue();
        out << byteToWrite;
    }

    if (this->palFilePath == filePath) {
        this->modified = false;
    } else {
        // -- do not update, the user is creating a new one and the original needs to be preserved
        // this->modified = false;
        // this->palFilePath = filePath;
    }
    return true;
}

bool D1Pal::isModified() const
{
    return this->modified;
}

void D1Pal::setModified(bool modified)
{
    this->modified = modified;
}

QString D1Pal::getFilePath()
{
    return this->palFilePath;
}

QString D1Pal::getDefaultPath() const
{
    return DEFAULT_PATH;
}

QString D1Pal::getDefaultName() const
{
    return DEFAULT_NAME;
}

QColor D1Pal::getColor(quint8 index)
{
    return this->colors[index];
}

QColor D1Pal::getDisplayColor(quint8 index)
{
    return this->colors[this->cycling ? this->cycledIndex(index) : index];
}

// Ramps of 16 colors, but the colors 128-159 are ramps of 8
static int rampSize(quint8 index)
{
    return index >= 128 && index < 160 ? 8 : 16;
}

std::pair<int, int> D1Pal::rampOf(quint8 index)
{
    if (index == 0 || index == D1PAL_COLORS - 1)
        return { index, index };

    const int size = rampSize(index);
    const int first = index / size * size;
    return { std::max(first, 1), std::min(first + size - 1, D1PAL_COLORS - 2) };
}

// Where a color of the range [first, last] comes from after rotating the range by steps, down (towards first) or up
static quint8 rotatedIndex(quint8 index, int first, int last, unsigned steps, bool down)
{
    const unsigned count = last - first + 1;
    const unsigned offset = (index - first + (down ? steps : count - steps % count)) % count;
    return first + offset;
}

// The entry the game draws a color with at a light level, the same as the light tables of the game
static quint8 litIndex(quint8 index, D1PAL_CYCLE_TYPE type, int lightLevel)
{
    if (index == 0)
        return 0;

    if ((type == D1PAL_CYCLE_TYPE::CRYPT || type == D1PAL_CYCLE_TYPE::NEST) && index < 16) {
        // The lava stays bright, and is never completely black
        return lightLevel == D1PAL_DARKEST_LIGHT ? 1 : index;
    }
    if (lightLevel == D1PAL_DARKEST_LIGHT)
        return 0;
    if (type == D1PAL_CYCLE_TYPE::HELL && index < 32) {
        // The blood walls use the colors 1-16, and again backwards at 31-17
        const int step = index <= 16 ? index : 32 - index;
        return 1 + (D1PAL_DARKEST_LIGHT - lightLevel) * step / 16;
    }
    // Fully lit tiles are drawn without a light table, except in hell
    if (lightLevel == 0 && type != D1PAL_CYCLE_TYPE::HELL)
        return index;

    const int color = index + lightLevel * rampSize(index) / 16;
    return color > D1Pal::rampOf(index).second ? 0 : color;
}

QColor D1Pal::getLitColor(quint8 index, D1PAL_CYCLE_TYPE type, int lightLevel) const
{
    if (type == D1PAL_CYCLE_TYPE::HELL) {
        // Hell cycles its light tables instead of the palette
        if (this->cycling && index >= 1 && index < 32)
            index = rotatedIndex(index, 1, 31, this->cycleTicks, true);
        return this->colors[litIndex(index, type, lightLevel)];
    }
    const quint8 lit = litIndex(index, type, lightLevel);
    return this->colors[this->cycling ? this->cycledIndex(lit) : lit];
}

void D1Pal::setColor(quint8 index, QColor color)
{
    this->colors[index] = color;
    this->modified = true;
}

bool D1Pal::isFiller(quint8 index) const
{
    // an entry that was given another color is used like any other
    return this->fillers[index] && this->colors[index] == QColor(255, 0, 255);
}

void D1Pal::setFiller(quint8 index, bool filler)
{
    this->fillers[index] = filler;
}

void D1Pal::resetColors()
{
    this->cycling = false;
}

void D1Pal::cycleColors(D1PAL_CYCLE_TYPE type)
{
    if (!this->cycling || this->cycleType != type) {
        this->cycling = true;
        this->cycleType = type;
        this->cycleTicks = 0;
    }
    this->cycleTicks++;
}

quint8 D1Pal::cycledIndex(quint8 index) const
{
    if (index == 0 || index >= 32)
        return index;

    const unsigned ticks = this->cycleTicks;
    switch (this->cycleType) {
    case D1PAL_CYCLE_TYPE::CAVES:
        // The water and lava move down the colors 1-31 every tick
        return rotatedIndex(index, 1, 31, ticks, true);
    case D1PAL_CYCLE_TYPE::HELL: {
        // The colors are cycled in the light tables, which in hell show the colors 1-16 at 1-16 and again backwards at
        // 31-17, for the blood walls. Fully lit:
        const quint8 lit = rotatedIndex(index, 1, 31, ticks, true);
        return lit <= 16 ? lit : 32 - lit;
    }
    case D1PAL_CYCLE_TYPE::CRYPT:
        // The lava (1-15) moves up the colors every other tick, the glow (16-31) every tick
        if (index < 16)
            return rotatedIndex(index, 1, 15, (ticks + 1) / 2, false);
        return rotatedIndex(index, 16, 31, ticks, false);
    case D1PAL_CYCLE_TYPE::NEST:
        // The bubbles (1-8) and the waves (9-15) move up the colors every third tick
        if (index < 16)
            return index <= 8 ? rotatedIndex(index, 1, 8, ticks / 3, false) : rotatedIndex(index, 9, 15, ticks / 3, false);
        return index;
    }
    return index;
}
