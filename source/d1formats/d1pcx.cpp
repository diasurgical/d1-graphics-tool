#include "d1pcx.h"

#include <algorithm>
#include <cstring>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QVector>
#include <QtEndian>

#include "d1gfx.h"
#include "d1image.h"

namespace {

constexpr int PCX_HEADER_SIZE = 128;
constexpr quint8 PCX_MANUFACTURER = 0x0A;
constexpr quint8 PCX_ENCODING_RLE = 1;
constexpr quint8 PCX_RUN_FLAG = 0xC0;
constexpr int PCX_MAX_RUN = 0x3F;
// the 256 color palette at the end of the file is preceded by this marker
constexpr quint8 PCX_PALETTE_MARKER = 0x0C;
constexpr int PCX_PALETTE_SIZE = 1 + 256 * 3;
constexpr int DEFAULT_DPI = 72;

struct PcxHeader {
    quint8 version;
    quint8 encoding;
    quint8 bitsPerPixel;
    int width;
    int height;
    int hDpi;
    int vDpi;
    const quint8 *egaPalette; // 16 colors
    int planes;
    int bytesPerLine;
};

int readLE16(const char *data)
{
    return qFromLittleEndian<quint16>(reinterpret_cast<const uchar *>(data));
}

void writeLE16(QByteArray &out, int value)
{
    out.append(static_cast<char>(value & 0xFF));
    out.append(static_cast<char>((value >> 8) & 0xFF));
}

bool parseHeader(const QByteArray &data, PcxHeader &header)
{
    if (data.size() < PCX_HEADER_SIZE || static_cast<quint8>(data[0]) != PCX_MANUFACTURER) {
        return false;
    }
    header.version = data[1];
    header.encoding = data[2];
    header.bitsPerPixel = data[3];
    const int xMin = readLE16(data.constData() + 4);
    const int yMin = readLE16(data.constData() + 6);
    const int xMax = readLE16(data.constData() + 8);
    const int yMax = readLE16(data.constData() + 10);
    header.hDpi = readLE16(data.constData() + 12);
    header.vDpi = readLE16(data.constData() + 14);
    header.egaPalette = reinterpret_cast<const quint8 *>(data.constData() + 16);
    header.planes = static_cast<quint8>(data[65]);
    header.bytesPerLine = readLE16(data.constData() + 66);
    header.width = xMax - xMin + 1;
    header.height = yMax - yMin + 1;

    if (header.version > 5 || header.encoding > PCX_ENCODING_RLE || header.width <= 0 || header.height <= 0) {
        return false;
    }
    switch (header.bitsPerPixel) {
    case 8:
        // paletted, RGB or RGBA
        if (header.planes != 1 && header.planes != 3 && header.planes != 4) {
            return false;
        }
        break;
    case 1:
    case 2:
    case 4:
        // up to 16 colors from the EGA palette of the header
        if (header.planes < 1 || header.bitsPerPixel * header.planes > 4) {
            return false;
        }
        break;
    default:
        return false;
    }
    return header.bytesPerLine >= (header.width * header.bitsPerPixel + 7) / 8;
}

// Unpacks the (planar) scanlines, runs are allowed to continue on the next scanline
bool decodePixelData(const QByteArray &data, const PcxHeader &header, QByteArray &pixelData)
{
    const qsizetype size = static_cast<qsizetype>(header.height) * header.planes * header.bytesPerLine;
    pixelData.resize(size);
    uchar *dst = reinterpret_cast<uchar *>(pixelData.data());
    const uchar *src = reinterpret_cast<const uchar *>(data.constData());
    const uchar *srcEnd = src + data.size();

    if (header.encoding != PCX_ENCODING_RLE) {
        if (srcEnd - src < size) {
            return false;
        }
        memcpy(dst, src, size);
        return true;
    }

    qsizetype pos = 0;
    while (pos < size) {
        if (src == srcEnd) {
            return false;
        }
        quint8 value = *src++;
        int count = 1;
        if ((value & PCX_RUN_FLAG) == PCX_RUN_FLAG) {
            if (src == srcEnd) {
                return false;
            }
            count = value & PCX_MAX_RUN;
            value = *src++;
        }
        count = static_cast<int>(std::min<qsizetype>(count, size - pos));
        memset(dst + pos, value, count);
        pos += count;
    }
    return true;
}

QVector<QRgb> readPalette(const QByteArray &data, const PcxHeader &header)
{
    QVector<QRgb> colors;
    if (header.bitsPerPixel == 8) {
        // VGA palette at the end of the file, grayscale if it is missing
        const qsizetype offset = data.size() - PCX_PALETTE_SIZE;
        const bool hasPalette = offset >= 0 && static_cast<quint8>(data.constData()[offset]) == PCX_PALETTE_MARKER;
        const uchar *pal = reinterpret_cast<const uchar *>(data.constData() + offset + 1);
        for (int i = 0; i < 256; i++) {
            colors.append(hasPalette ? qRgb(pal[i * 3], pal[i * 3 + 1], pal[i * 3 + 2]) : qRgb(i, i, i));
        }
        return colors;
    }

    const int numColors = 1 << (header.bitsPerPixel * header.planes);
    const quint8 *pal = header.egaPalette;
    if (numColors == 2 && pal[0] == pal[3] && pal[1] == pal[4] && pal[2] == pal[5]) {
        // monochrome images usually leave the palette empty
        return { qRgb(0, 0, 0), qRgb(255, 255, 255) };
    }
    for (int i = 0; i < numColors; i++) {
        colors.append(qRgb(pal[i * 3], pal[i * 3 + 1], pal[i * 3 + 2]));
    }
    return colors;
}

bool decodeImage(const QByteArray &fileData, QImage &image)
{
    PcxHeader header;
    if (!parseHeader(fileData, header)) {
        return false;
    }
    const QByteArray data = fileData.mid(PCX_HEADER_SIZE);
    QByteArray pixelData;
    if (!decodePixelData(data, header, pixelData)) {
        return false;
    }
    const uchar *pixels = reinterpret_cast<const uchar *>(pixelData.constData());
    const int stride = header.planes * header.bytesPerLine;

    if (header.bitsPerPixel == 8 && header.planes != 1) {
        // separate planes for red, green, blue (and alpha)
        const bool hasAlpha = header.planes == 4;
        image = QImage(header.width, header.height, hasAlpha ? QImage::Format_ARGB32 : QImage::Format_RGB32);
        if (image.isNull()) {
            return false;
        }
        for (int y = 0; y < header.height; y++) {
            const uchar *line = pixels + y * stride;
            QRgb *dst = reinterpret_cast<QRgb *>(image.scanLine(y));
            for (int x = 0; x < header.width; x++) {
                const int r = line[x];
                const int g = line[header.bytesPerLine + x];
                const int b = line[2 * header.bytesPerLine + x];
                const int a = hasAlpha ? line[3 * header.bytesPerLine + x] : 255;
                dst[x] = qRgba(r, g, b, a);
            }
        }
    } else {
        image = QImage(header.width, header.height, QImage::Format_Indexed8);
        if (image.isNull()) {
            return false;
        }
        image.setColorTable(readPalette(data, header));
        const int bpp = header.bitsPerPixel;
        const int mask = (1 << bpp) - 1;
        for (int y = 0; y < header.height; y++) {
            const uchar *line = pixels + y * stride;
            uchar *dst = image.scanLine(y);
            if (bpp == 8) {
                memcpy(dst, line, header.width);
                continue;
            }
            // packed pixels (most significant bits first), the bits of the planes are combined into the color index
            for (int x = 0; x < header.width; x++) {
                const int bitPos = x * bpp;
                const int shift = 8 - bpp - (bitPos % 8);
                int index = 0;
                for (int p = 0; p < header.planes; p++) {
                    index |= ((line[p * header.bytesPerLine + bitPos / 8] >> shift) & mask) << (p * bpp);
                }
                dst[x] = index;
            }
        }
    }

    if (header.hDpi > 0 && header.vDpi > 0) {
        image.setDotsPerMeterX(qRound(header.hDpi / 0.0254));
        image.setDotsPerMeterY(qRound(header.vDpi / 0.0254));
    }
    return true;
}

// Map an image to 256 colors, using its own colors if possible
QImage quantize(const QImage &image)
{
    if (image.colorCount() != 0) {
        // already indexed
        return image.convertToFormat(QImage::Format_Indexed8);
    }

    // PCX has no transparency, write the transparent pixels as black
    QImage opaque = image.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < opaque.height(); y++) {
        QRgb *line = reinterpret_cast<QRgb *>(opaque.scanLine(y));
        for (int x = 0; x < opaque.width(); x++) {
            line[x] = qAlpha(line[x]) < COLOR_ALPHA_LIMIT ? qRgb(0, 0, 0) : (line[x] | 0xFF000000);
        }
    }
    // Qt uses the exact colors if there are no more than 256 of them
    return opaque.convertToFormat(QImage::Format_RGB32).convertToFormat(QImage::Format_Indexed8, Qt::ThresholdDither | Qt::AvoidDither);
}

void encodeLine(QByteArray &out, const uchar *line, int length)
{
    int i = 0;
    while (i < length) {
        const uchar value = line[i];
        int run = 1;
        while (i + run < length && run < PCX_MAX_RUN && line[i + run] == value) {
            run++;
        }
        if (run > 1 || (value & PCX_RUN_FLAG) == PCX_RUN_FLAG) {
            out.append(static_cast<char>(PCX_RUN_FLAG | run));
        }
        out.append(static_cast<char>(value));
        i += run;
    }
}

int dotsPerMeterToDpi(int dotsPerMeter)
{
    return dotsPerMeter > 0 ? qRound(dotsPerMeter * 0.0254) : DEFAULT_DPI;
}

} // namespace

bool D1Pcx::canRead(QIODevice *device)
{
    PcxHeader header;
    return device != nullptr && parseHeader(device->peek(PCX_HEADER_SIZE), header);
}

bool D1Pcx::read(QIODevice *device, QImage &image)
{
    return decodeImage(device->readAll(), image);
}

bool D1Pcx::write(QIODevice *device, const QImage &image, D1Pal *pal)
{
    const QImage indexed = pal != nullptr ? D1ImageFrame::toIndexed(image, pal) : quantize(image);
    const int width = indexed.width();
    const int height = indexed.height();
    if (indexed.isNull() || width > 0x10000 || height > 0x10000) {
        return false;
    }
    // scanlines must have an even number of bytes
    const int bytesPerLine = (width + 1) & ~1;

    QByteArray out;
    out.append(static_cast<char>(PCX_MANUFACTURER));
    out.append(5); // version 3.0 (with 256 color palette)
    out.append(static_cast<char>(PCX_ENCODING_RLE));
    out.append(8); // bits per pixel
    writeLE16(out, 0);
    writeLE16(out, 0);
    writeLE16(out, width - 1);
    writeLE16(out, height - 1);
    writeLE16(out, dotsPerMeterToDpi(indexed.dotsPerMeterX()));
    writeLE16(out, dotsPerMeterToDpi(indexed.dotsPerMeterY()));
    out.append(48, '\0'); // EGA palette
    out.append('\0');     // reserved
    out.append(1);        // planes
    writeLE16(out, bytesPerLine);
    writeLE16(out, 1); // color palette
    out.append(PCX_HEADER_SIZE - out.size(), '\0');

    for (int y = 0; y < height; y++) {
        encodeLine(out, indexed.constScanLine(y), width);
        // Keep the padding byte out of the pixel runs: DevilutionX decodes
        // exactly width pixels and then skips one raw byte.
        if (bytesPerLine != width) {
            out.append('\0');
        }
    }

    out.append(static_cast<char>(PCX_PALETTE_MARKER));
    const QVector<QRgb> colorTable = indexed.colorTable();
    for (int i = 0; i < 256; i++) {
        const QRgb color = i < colorTable.size() ? colorTable[i] : qRgb(0, 0, 0);
        out.append(static_cast<char>(qRed(color)));
        out.append(static_cast<char>(qGreen(color)));
        out.append(static_cast<char>(qBlue(color)));
    }

    return device->write(out) == out.size();
}

bool D1Pcx::save(const QString &filePath, const QImage &image, D1Pal *pal)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    return write(&file, image, pal);
}

static QRegularExpressionMatch matchFontName(const QString &filePath)
{
    static const QRegularExpression fontName("^font(\\d+)[a-z]?$", QRegularExpression::CaseInsensitiveOption);
    return fontName.match(QFileInfo(filePath).completeBaseName());
}

// Diablo's UI art is drawn with a pure green palette entry as the transparent color: index 32 in the fonts and 250 in
// the other images. Their palettes fill many unused entries with the same green, so only that one index is transparent.
// Returns -1 if the palette has no pure green.
static int colorKeyIndex(const QString &filePath, const QVector<QRgb> &colorTable)
{
    const QRgb colorKey = qRgb(0, 255, 0);
    const int preferred = matchFontName(filePath).hasMatch() ? 32 : 250;
    if (preferred < colorTable.size() && (colorTable[preferred] | 0xFF000000) == colorKey) {
        return preferred;
    }
    for (int i = 0; i < colorTable.size(); i++) {
        if ((colorTable[i] | 0xFF000000) == colorKey) {
            return i;
        }
    }
    return -1;
}

// The glyph height of a font (fontNN?.pcx), read from the fontNN.bin next to it: the space width, the glyph height and
// the width of each glyph. The glyphs are stacked vertically in the PCX. Returns 0 if the file is not a font.
static int fontGlyphHeight(const QString &filePath, int imageHeight)
{
    const QRegularExpressionMatch match = matchFontName(filePath);
    if (!match.hasMatch()) {
        return 0;
    }

    const QDir dir = QFileInfo(filePath).dir();
    QFile binFile(dir.filePath("font" + match.captured(1) + ".bin"));
    if (!binFile.exists()) {
        binFile.setFileName(dir.filePath("FONT" + match.captured(1) + ".BIN"));
    }
    if (!binFile.open(QIODevice::ReadOnly)) {
        return 0;
    }

    const QByteArray header = binFile.read(2);
    if (header.size() != 2) {
        return 0;
    }
    const int glyphHeight = static_cast<quint8>(header[1]);
    if (glyphHeight == 0 || imageHeight % glyphHeight != 0) {
        return 0;
    }
    return glyphHeight;
}

bool D1Pcx::load(D1Gfx &gfx, const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    QImage image;
    if (!read(&file, image) || image.width() == 0 || image.height() == 0) {
        return false;
    }

    int frameHeight = fontGlyphHeight(filePath, image.height());
    if (frameHeight == 0) {
        frameHeight = image.height();
    }

    QList<D1GfxFrame> frames;
    if (image.format() == QImage::Format_Indexed8) {
        const int transparentIndex = colorKeyIndex(filePath, image.colorTable());

        for (int top = 0; top < image.height(); top += frameHeight) {
            D1GfxFrame frame;
            frame.width = image.width();
            frame.height = frameHeight;
            for (int y = top; y < top + frameHeight; y++) {
                const uchar *line = image.constScanLine(y);
                QList<D1GfxPixel> pixelLine;
                for (int x = 0; x < frame.width; x++) {
                    pixelLine.append(line[x] == transparentIndex ? D1GfxPixel::transparentPixel() : D1GfxPixel::colorPixel(line[x]));
                }
                frame.pixels.append(pixelLine);
            }
            frames.append(frame);
        }
    } else {
        for (int top = 0; top < image.height(); top += frameHeight) {
            D1GfxFrame frame;
            if (!D1ImageFrame::load(frame, image.copy(0, top, image.width(), frameHeight), gfx.palette)) {
                return false;
            }
            frames.append(frame);
        }
    }

    gfx.frames = frames;
    gfx.groupFrameIndices.clear();
    gfx.groupFrameIndices.append(qMakePair(0, frames.count() - 1));
    gfx.isTileset_ = false;
    gfx.gfxFilePath = filePath;
    gfx.modified = false;
    return true;
}

bool D1Pcx::canSave(D1Gfx &gfx)
{
    if (gfx.frames.isEmpty() || gfx.palette == nullptr) {
        return false;
    }
    for (const D1GfxFrame &frame : gfx.frames) {
        if (frame.width != gfx.frames[0].width) {
            return false;
        }
    }
    return true;
}

bool D1Pcx::save(D1Gfx &gfx, const QString &filePath)
{
    if (!canSave(gfx)) {
        return false;
    }

    int height = 0;
    for (const D1GfxFrame &frame : gfx.frames) {
        height += frame.height;
    }
    QImage image(gfx.frames[0].width, height, QImage::Format_Indexed8);
    if (image.isNull()) {
        return false;
    }

    QVector<QRgb> colorTable;
    for (int i = 0; i < D1PAL_COLORS; i++) {
        colorTable.append(gfx.palette->getColor(i).rgb());
    }
    image.setColorTable(colorTable);
    const quint8 transparentIndex = std::max(colorKeyIndex(filePath, colorTable), 0);

    int top = 0;
    for (const D1GfxFrame &frame : gfx.frames) {
        for (int y = 0; y < frame.height; y++) {
            uchar *line = image.scanLine(top + y);
            for (int x = 0; x < frame.width; x++) {
                const D1GfxPixel pixel = frame.pixels[y][x];
                line[x] = pixel.isTransparent() ? transparentIndex : pixel.getPaletteIndex();
            }
        }
        top += frame.height;
    }

    if (!save(filePath, image)) {
        return false;
    }

    gfx.gfxFilePath = filePath;
    gfx.modified = false;
    return true;
}
