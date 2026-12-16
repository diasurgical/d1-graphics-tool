#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include <QByteArray>
#include <QString>
#include <QTemporaryFile>

class QIODevice;

// Writer for the Smacker videos (.smk) of the game
namespace Smacker {

// A color with 6 bits per channel, which is all the format stores
using Color = std::array<uint8_t, 3>;
using Palette = std::array<Color, 256>;

// Index 255 is never used in a frame, the encoder needs values that can not occur in the pictures
constexpr int MAX_COLORS = 255;
// Pictures are made of blocks of 4x4 pixels
constexpr int BLOCK_SIZE = 4;

// The 8 bit value the decoders show for a 6 bit channel
constexpr int channelValue(int value)
{
    return (value << 2) | (value >> 4);
}

// The brightness of a 6 bit channel on a scale where equal steps look more alike: the videos of the game are dark, and
// the plain values make too little of the differences between dark colors. From 0 to 255.
const std::array<int, 64> &perceivedValues();

struct Sound {
    int sampleRate = 0;
    // 1 or 2, 0 for a video without sound
    int channels = 0;
    // interleaved
    std::vector<int16_t> samples;
};

/**
 * Encodes the version of the format the game came with (SMK2).
 *
 * The codes for the pictures are shared by the whole video, so the frames are kept in a temporary file until the last
 * one is added.
 */
class Encoder {
public:
    // The size must be a multiple of BLOCK_SIZE
    Encoder(int width, int height, int fps, Sound sound);

    /**
     * Add a frame of width * height color indices below MAX_COLORS. The larger lambda, the more the picture may differ
     * from it to save space: the squared difference of the perceived colors that is worth a bit, 0 is lossless.
     * Returns false if the temporary file can not be written.
     */
    bool addFrame(const uint8_t *pixels, const Palette &palette, double lambda);

    // Write the video, after adding all of its frames. Returns false and sets error on failure.
    bool write(QIODevice &output, QString &error);

private:
    enum Tree {
        MaskTree,
        PairTree,
        PixelsTree,
        TypeTree,
        TreeCount,
    };

    // The three last values of a tree, which have codes of their own
    using Recent = std::array<uint16_t, 3>;

    struct Block {
        int type;
        // color of a filled block, pair of colors of a two-color block
        uint16_t value;
        uint16_t mask;
        // the pairs of pixels of a full block, in the order they are stored
        std::array<uint16_t, 8> pixels;
    };

    struct Frame {
        QByteArray palette;
        qint64 tokensOffset;
        qint64 tokenCount;
    };

    Block chooseBlock(const uint8_t *target, const uint8_t *previous, double lambda) const;
    double valueCost(Tree tree, uint16_t value) const;
    void addToken(Tree tree, uint16_t value);
    QByteArray encodePalette(const Palette &palette) const;
    void updateDistances(const Palette &palette);
    QByteArray encodeSound(int frame) const;

    int width;
    int height;
    int fps;
    Sound sound;

    std::vector<uint8_t> picture;
    Palette currentPalette {};
    // squared perceived difference of each pair of colors of the palette
    std::vector<int> distances;

    std::array<Recent, TreeCount> recent {};
    // how often each value of a tree is used
    std::array<std::vector<uint32_t>, TreeCount> counts;
    std::array<uint64_t, TreeCount> totals {};
    // the tree and value of each code of the current frame
    std::vector<uint32_t> tokens;

    std::vector<Frame> frames;
    QTemporaryFile tokenFile;
};

} // namespace Smacker
