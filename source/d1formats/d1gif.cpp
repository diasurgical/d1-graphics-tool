#include "d1gif.h"

#include <algorithm>
#include <climits>
#include <vector>

#include <QFile>
#include <QHash>

#include "d1image.h"

namespace {

constexpr int GIF_MAX_COLORS = 256;
constexpr int LZW_MAX_CODE_BITS = 12;
constexpr int LZW_MAX_CODES = 1 << LZW_MAX_CODE_BITS;

void writeLE16(QByteArray &out, int value)
{
    out.append(static_cast<char>(value & 0xFF));
    out.append(static_cast<char>((value >> 8) & 0xFF));
}

// Packs variable-length codes LSB-first and emits them as GIF data sub-blocks
class GifBitWriter {
public:
    explicit GifBitWriter(QByteArray &out)
        : out(out)
    {
    }

    void writeCode(int code, int codeSize)
    {
        bitBuffer |= static_cast<quint32>(code) << bitCount;
        bitCount += codeSize;
        while (bitCount >= 8) {
            writeByte(bitBuffer & 0xFF);
            bitBuffer >>= 8;
            bitCount -= 8;
        }
    }

    void finish()
    {
        if (bitCount > 0) {
            writeByte(bitBuffer & 0xFF);
        }
        flushBlock();
        out.append('\0'); // block terminator
    }

private:
    void writeByte(quint8 byte)
    {
        block[blockSize++] = byte;
        if (blockSize == 255) {
            flushBlock();
        }
    }

    void flushBlock()
    {
        if (blockSize == 0) {
            return;
        }
        out.append(static_cast<char>(blockSize));
        out.append(reinterpret_cast<const char *>(block), blockSize);
        blockSize = 0;
    }

    QByteArray &out;
    quint32 bitBuffer = 0;
    int bitCount = 0;
    quint8 block[255];
    int blockSize = 0;
};

void writeLzwData(QByteArray &out, const std::vector<quint8> &indices, int minCodeSize)
{
    out.append(static_cast<char>(minCodeSize));

    const int clearCode = 1 << minCodeSize;
    const int endCode = clearCode + 1;

    // dictionary[prefix * 256 + suffix] -> code (0 = no entry, valid entries are always above endCode)
    std::vector<quint16> dictionary(LZW_MAX_CODES * GIF_MAX_COLORS, 0);
    int codeSize = minCodeSize + 1;
    int lastCode = endCode;

    GifBitWriter writer(out);
    writer.writeCode(clearCode, codeSize);

    int prefix = indices[0];
    for (size_t i = 1; i < indices.size(); i++) {
        const quint8 suffix = indices[i];
        const quint16 existing = dictionary[prefix * GIF_MAX_COLORS + suffix];
        if (existing != 0) {
            prefix = existing;
            continue;
        }

        writer.writeCode(prefix, codeSize);

        lastCode++;
        dictionary[prefix * GIF_MAX_COLORS + suffix] = lastCode;
        if (lastCode >= (1 << codeSize) && codeSize < LZW_MAX_CODE_BITS) {
            codeSize++;
        }
        if (lastCode == LZW_MAX_CODES - 1) {
            // the table is full, start over
            writer.writeCode(clearCode, codeSize);
            std::fill(dictionary.begin(), dictionary.end(), 0);
            codeSize = minCodeSize + 1;
            lastCode = endCode;
        }

        prefix = suffix;
    }

    writer.writeCode(prefix, codeSize);
    // the decoder adds a table entry after reading the last code, which can widen the code of the end marker
    if (lastCode + 1 >= (1 << codeSize) && codeSize < LZW_MAX_CODE_BITS) {
        codeSize++;
    }
    writer.writeCode(endCode, codeSize);
    writer.finish();
}

int colorDistance(QRgb a, QRgb b)
{
    int dr = qRed(a) - qRed(b);
    int dg = qGreen(a) - qGreen(b);
    int db = qBlue(a) - qBlue(b);
    return dr * dr + dg * dg + db * db;
}

} // namespace

bool D1Gif::save(const QString &filePath, const QList<QImage> &images, int frameDelayMs)
{
    if (images.isEmpty()) {
        return false;
    }

    const int width = images[0].width();
    const int height = images[0].height();
    if (width <= 0 || height <= 0 || width > 0xFFFF || height > 0xFFFF) {
        return false;
    }

    QList<QImage> frames;
    for (const QImage &image : images) {
        if (image.width() != width || image.height() != height) {
            return false;
        }
        frames.append(image.convertToFormat(QImage::Format_ARGB32));
    }

    // collect the colors
    QHash<QRgb, int> colorUsage;
    bool hasTransparency = false;
    for (const QImage &frame : frames) {
        for (int y = 0; y < height; y++) {
            const QRgb *line = reinterpret_cast<const QRgb *>(frame.constScanLine(y));
            for (int x = 0; x < width; x++) {
                if (qAlpha(line[x]) < COLOR_ALPHA_LIMIT) {
                    hasTransparency = true;
                } else {
                    colorUsage[line[x] | 0xFF000000]++;
                }
            }
        }
    }

    // build the color table, keeping the most used colors if there are too many
    std::vector<QRgb> colorTable;
    colorTable.reserve(colorUsage.size());
    for (auto it = colorUsage.cbegin(); it != colorUsage.cend(); ++it) {
        colorTable.push_back(it.key());
    }
    const size_t maxColors = hasTransparency ? GIF_MAX_COLORS - 1 : GIF_MAX_COLORS;
    if (colorTable.size() > maxColors) {
        std::sort(colorTable.begin(), colorTable.end(), [&colorUsage](QRgb a, QRgb b) {
            return colorUsage[a] > colorUsage[b];
        });
        colorTable.resize(maxColors);
    }
    QHash<QRgb, quint8> colorIndices;
    for (size_t i = 0; i < colorTable.size(); i++) {
        colorIndices[colorTable[i]] = static_cast<quint8>(i);
    }
    const int transparentIndex = static_cast<int>(colorTable.size());
    if (hasTransparency) {
        colorTable.push_back(0xFF000000);
    }

    auto colorIndex = [&](QRgb color) -> quint8 {
        auto it = colorIndices.constFind(color);
        if (it != colorIndices.cend()) {
            return it.value();
        }
        // dropped color, use the closest one
        int best = 0;
        int bestDistance = INT_MAX;
        for (int i = 0; i < transparentIndex; i++) {
            int distance = colorDistance(color, colorTable[i]);
            if (distance < bestDistance) {
                bestDistance = distance;
                best = i;
            }
        }
        colorIndices[color] = static_cast<quint8>(best);
        return static_cast<quint8>(best);
    };

    int tableBits = 1;
    while ((1 << tableBits) < static_cast<int>(colorTable.size())) {
        tableBits++;
    }
    colorTable.resize(1 << tableBits, 0xFF000000);

    const bool animated = frames.count() > 1;

    QByteArray out;
    out.append("GIF89a");
    // logical screen descriptor
    writeLE16(out, width);
    writeLE16(out, height);
    out.append(static_cast<char>(0x80 | ((tableBits - 1) << 4) | (tableBits - 1))); // global color table
    out.append(static_cast<char>(hasTransparency ? transparentIndex : 0));          // background color
    out.append('\0');                                                               // pixel aspect ratio
    for (QRgb color : colorTable) {
        out.append(static_cast<char>(qRed(color)));
        out.append(static_cast<char>(qGreen(color)));
        out.append(static_cast<char>(qBlue(color)));
    }

    if (animated) {
        // loop forever
        out.append("\x21\xFF\x0B" "NETSCAPE2.0" "\x03\x01", 16);
        writeLE16(out, 0);
        out.append('\0');
    }

    const int delay = (frameDelayMs + 5) / 10; // GIF delays are in 1/100 s
    std::vector<quint8> indices(static_cast<size_t>(width) * height);
    for (const QImage &frame : frames) {
        if (animated || hasTransparency) {
            // graphic control extension
            out.append("\x21\xF9\x04", 3);
            // restore to background between frames, otherwise transparent pixels would show the previous frame
            int disposal = animated ? 2 : 0;
            out.append(static_cast<char>((disposal << 2) | (hasTransparency ? 1 : 0)));
            writeLE16(out, animated ? delay : 0);
            out.append(static_cast<char>(hasTransparency ? transparentIndex : 0));
            out.append('\0');
        }

        // image descriptor
        out.append('\x2C');
        writeLE16(out, 0);
        writeLE16(out, 0);
        writeLE16(out, width);
        writeLE16(out, height);
        out.append('\0');

        size_t n = 0;
        for (int y = 0; y < height; y++) {
            const QRgb *line = reinterpret_cast<const QRgb *>(frame.constScanLine(y));
            for (int x = 0; x < width; x++) {
                if (qAlpha(line[x]) < COLOR_ALPHA_LIMIT) {
                    indices[n++] = transparentIndex;
                } else {
                    indices[n++] = colorIndex(line[x] | 0xFF000000);
                }
            }
        }
        writeLzwData(out, indices, std::max(2, tableBits));
    }

    out.append('\x3B'); // trailer

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    return file.write(out) == out.size();
}
