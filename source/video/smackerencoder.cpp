#include "smackerencoder.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <queue>
#include <utility>

#include <QIODevice>

namespace Smacker {

namespace {

enum BlockType {
    TwoColors = 0,
    Full = 1,
    Skip = 2,
    Fill = 3,
};

constexpr int BLOCK_PIXELS = BLOCK_SIZE * BLOCK_SIZE;

// The numbers of equal blocks in a row a single code can stand for
constexpr int RUN_LENGTHS = 64;
constexpr int runLength(int index)
{
    return index < 59 ? index + 1 : 128 << (index - 59);
}

// The codes for the three last values of a tree are marked by values that never occur themselves. Those are the ones
// with the unused color 255, and for the masks the ones of a single color, which are filled blocks, and a pattern that
// is stored inverted instead, with the colors swapped.
constexpr uint16_t INVERTED_MASK = 0x6996;
constexpr std::array<uint16_t, 3> MASK_MARKERS = { 0x0000, 0xFFFF, INVERTED_MASK };
constexpr std::array<uint16_t, 3> COLOR_MARKERS = { 0xFFFF, 0xFFFE, 0xFFFD };

constexpr uint32_t AUDIO_COMPRESSED = 0x80000000;
constexpr uint32_t AUDIO_PRESENT = 0x40000000;
constexpr uint32_t AUDIO_16BIT = 0x20000000;
constexpr uint32_t AUDIO_STEREO = 0x10000000;
constexpr int AUDIO_TRACKS = 7;

constexpr uint8_t FRAME_PALETTE = 0x01;
constexpr uint8_t FRAME_AUDIO = 0x02;

class BitWriter {
public:
    void write(uint64_t value, int count)
    {
        for (int i = 0; i < count; i++) {
            if (this->used == 0) {
                this->data.append('\0');
            }
            if ((value >> i) & 1) {
                this->data[this->data.size() - 1] = static_cast<char>(static_cast<uint8_t>(this->data.back()) | (1 << this->used));
            }
            this->used = (this->used + 1) % 8;
        }
    }

    // The decoders read whole 32 bit words, and the sizes of the frames are multiples of four
    QByteArray finish()
    {
        while (this->data.size() % 4 != 0) {
            this->data.append('\0');
        }
        return this->data;
    }

private:
    QByteArray data;
    int used = 0;
};

void append32(QByteArray &data, uint32_t value)
{
    for (int shift = 0; shift < 32; shift += 8) {
        data.append(static_cast<char>((value >> shift) & 0xFF));
    }
}

class HuffmanTree {
public:
    explicit HuffmanTree(const std::vector<uint64_t> &counts)
        : codes(counts.size())
    {
        // the index breaks ties, to get the same file on every platform
        using Entry = std::pair<uint64_t, int>;
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> queue;
        for (size_t value = 0; value < counts.size(); value++) {
            if (counts[value] != 0) {
                queue.emplace(counts[value], static_cast<int>(this->nodes.size()));
                this->nodes.push_back({ -1, -1, static_cast<int>(value) });
            }
        }
        this->leaves = static_cast<int>(this->nodes.size());
        while (queue.size() > 1) {
            const Entry a = queue.top();
            queue.pop();
            const Entry b = queue.top();
            queue.pop();
            queue.emplace(a.first + b.first, static_cast<int>(this->nodes.size()));
            this->nodes.push_back({ a.second, b.second, -1 });
        }
        if (!this->nodes.empty()) {
            this->assignCodes(this->root(), 0, 0);
        }
    }

    bool isEmpty() const
    {
        return this->nodes.empty();
    }

    int nodeCount() const
    {
        return static_cast<int>(this->nodes.size());
    }

    void writeCode(BitWriter &bits, int value) const
    {
        bits.write(this->codes[value].bits, this->codes[value].length);
    }

    template <typename WriteValue>
    void writeTree(BitWriter &bits, const WriteValue &writeValue) const
    {
        this->writeNode(bits, this->root(), writeValue);
    }

    // The values from the first to the last leaf
    template <typename Visit>
    void forEachValue(const Visit &visit) const
    {
        for (int i = 0; i < this->leaves; i++) {
            visit(this->nodes[i].value);
        }
    }

private:
    struct Node {
        int left;
        int right;
        int value;
    };

    struct Code {
        uint64_t bits = 0;
        int length = 0;
    };

    int root() const
    {
        return static_cast<int>(this->nodes.size()) - 1;
    }

    void assignCodes(int index, uint64_t bits, int length)
    {
        const Node &node = this->nodes[index];
        if (node.value >= 0) {
            this->codes[node.value] = { bits, length };
            return;
        }
        this->assignCodes(node.left, bits, length + 1);
        this->assignCodes(node.right, bits | (uint64_t { 1 } << length), length + 1);
    }

    template <typename WriteValue>
    void writeNode(BitWriter &bits, int index, const WriteValue &writeValue) const
    {
        const Node &node = this->nodes[index];
        if (node.value >= 0) {
            bits.write(0, 1);
            writeValue(node.value);
            return;
        }
        bits.write(1, 1);
        this->writeNode(bits, node.left, writeValue);
        this->writeNode(bits, node.right, writeValue);
    }

    std::vector<Node> nodes;
    std::vector<Code> codes;
    int leaves = 0;
};

// A tree of bytes. FFmpeg reads the value of a tree with a single leaf as 0, so such a tree gets a second one.
HuffmanTree byteTree(std::vector<uint64_t> counts)
{
    if (std::count_if(counts.begin(), counts.end(), [](uint64_t count) { return count != 0; }) == 1 && counts[0] == 0) {
        counts[0] = 1;
    }
    return HuffmanTree(counts);
}

void writeByteTree(BitWriter &bits, const HuffmanTree &tree)
{
    bits.write(1, 1);
    tree.writeTree(bits, [&bits](int value) { bits.write(value, 8); });
    bits.write(0, 1);
}

// A tree of 16 bit values, whose halves are compressed with trees of their own
void writeValueTree(BitWriter &bits, const HuffmanTree &tree, const std::array<uint16_t, 3> &markers)
{
    if (tree.isEmpty()) {
        bits.write(0, 1);
        return;
    }
    std::vector<uint64_t> lowCounts(256);
    std::vector<uint64_t> highCounts(256);
    tree.forEachValue([&](int value) {
        lowCounts[value & 0xFF]++;
        highCounts[value >> 8]++;
    });
    const HuffmanTree low = byteTree(lowCounts);
    const HuffmanTree high = byteTree(highCounts);

    bits.write(1, 1);
    writeByteTree(bits, low);
    writeByteTree(bits, high);
    for (uint16_t marker : markers) {
        bits.write(marker, 16);
    }
    tree.writeTree(bits, [&](int value) {
        low.writeCode(bits, value & 0xFF);
        high.writeCode(bits, value >> 8);
    });
    bits.write(0, 1);
}

// The memory the decoder of the game needs for a tree: its nodes, and the three last values
uint32_t treeMemory(const HuffmanTree &tree)
{
    return tree.isEmpty() ? 0 : (tree.nodeCount() + 3) * 4;
}

} // namespace

const std::array<int, 64> &perceivedValues()
{
    static const std::array<int, 64> VALUES = [] {
        std::array<int, 64> values {};
        for (int i = 0; i < 64; i++) {
            values[i] = static_cast<int>(std::lround(255 * std::pow(i / 63.0, 0.7)));
        }
        return values;
    }();
    return VALUES;
}

Encoder::Encoder(int width, int height, int fps, Sound sound)
    : width(width)
    , height(height)
    , fps(fps)
    , sound(std::move(sound))
    , picture(static_cast<size_t>(width) * height)
    , distances(256 * 256)
{
    for (std::vector<uint32_t> &treeCounts : this->counts) {
        treeCounts.resize(0x10000);
    }
}

void Encoder::updateDistances(const Palette &palette)
{
    const std::array<int, 64> &perceived = perceivedValues();
    for (int a = 0; a < 256; a++) {
        for (int b = 0; b < 256; b++) {
            const int red = perceived[palette[a][0]] - perceived[palette[b][0]];
            const int green = perceived[palette[a][1]] - perceived[palette[b][1]];
            const int blue = perceived[palette[a][2]] - perceived[palette[b][2]];
            this->distances[a * 256 + b] = red * red + green * green + blue * blue;
        }
    }
}

QByteArray Encoder::encodePalette(const Palette &palette) const
{
    // The first palette is written in full, as it can not refer to the one before it when the video loops
    const bool first = this->frames.empty();
    if (!first && palette == this->currentPalette) {
        return {};
    }
    QByteArray data(1, '\0');
    for (int i = 0; i < 256;) {
        int same = 0;
        while (!first && same < 128 && i + same < 256 && palette[i + same] == this->currentPalette[i + same]) {
            same++;
        }
        if (same != 0) {
            data.append(static_cast<char>(0x80 | (same - 1)));
            i += same;
            continue;
        }
        for (uint8_t channel : palette[i]) {
            data.append(static_cast<char>(channel));
        }
        i++;
    }
    while (data.size() % 4 != 0) {
        data.append('\0');
    }
    data[0] = static_cast<char>(data.size() / 4);
    return data;
}

// The approximate number of bits for a value
double Encoder::valueCost(Tree tree, uint16_t value) const
{
    const Recent &last = this->recent[tree];
    if (std::find(last.begin(), last.end(), value) != last.end()) {
        return 2;
    }
    // a value that was not used before also has to be added to the tree
    constexpr double NEW_VALUE_COST = 12;
    constexpr double MIN_TOTAL = 4096;
    const uint32_t count = this->counts[tree][value];
    const double bits = std::log2(std::max<double>(static_cast<double>(this->totals[tree]), MIN_TOTAL) / (count + 1));
    return count == 0 ? bits + NEW_VALUE_COST : std::max(bits, 1.0);
}

Encoder::Block Encoder::chooseBlock(const uint8_t *target, const uint8_t *previous, double lambda) const
{
    const int *distance = this->distances.data();
    Block best {};
    double bestCost = std::numeric_limits<double>::max();

    const auto consider = [&](const Block &block, double error, double bits) {
        const double cost = error + lambda * bits;
        // at the same cost the first one wins, they are tried from the smallest to the largest
        if (cost < bestCost) {
            bestCost = cost;
            best = block;
        }
    };

    // the previous picture has nothing to keep in the first frame, also when the video loops
    if (!this->frames.empty()) {
        int64_t error = 0;
        for (int i = 0; i < BLOCK_PIXELS; i++) {
            error += distance[target[i] * 256 + previous[i]];
        }
        Block block {};
        block.type = Skip;
        consider(block, static_cast<double>(error), 0.5);
        if (error == 0) {
            return best;
        }
    }

    // the colors of the block
    std::array<uint8_t, BLOCK_PIXELS> colors;
    std::array<int, BLOCK_PIXELS> uses;
    int colorCount = 0;
    for (int i = 0; i < BLOCK_PIXELS; i++) {
        const auto end = colors.begin() + colorCount;
        const auto it = std::find(colors.begin(), end, target[i]);
        if (it == end) {
            uses[colorCount] = 0;
            colors[colorCount++] = target[i];
        }
        uses[it - colors.begin()]++;
    }

    // the color of a group of pixels with the least error
    const auto bestColor = [&](const std::array<bool, BLOCK_PIXELS> &group, bool wanted, int64_t &error) {
        int color = -1;
        error = 0;
        for (int candidate = 0; candidate < colorCount; candidate++) {
            int64_t sum = 0;
            for (int i = 0; i < colorCount; i++) {
                if (group[i] == wanted) {
                    sum += static_cast<int64_t>(uses[i]) * distance[colors[candidate] * 256 + colors[i]];
                }
            }
            if (color < 0 || sum < error) {
                color = colors[candidate];
                error = sum;
            }
        }
        return color;
    };

    {
        std::array<bool, BLOCK_PIXELS> all {};
        int64_t error;
        Block block {};
        block.type = Fill;
        block.value = static_cast<uint16_t>(bestColor(all, false, error));
        consider(block, static_cast<double>(error), this->valueCost(TypeTree, static_cast<uint16_t>(Fill | (block.value << 8))));
    }
    if (colorCount == 1) {
        return best;
    }

    {
        // start from the two colors that differ most, and move the colors between the two groups until they fit
        int first = 0;
        int second = 1;
        int largest = -1;
        for (int a = 0; a < colorCount; a++) {
            for (int b = a + 1; b < colorCount; b++) {
                if (distance[colors[a] * 256 + colors[b]] > largest) {
                    largest = distance[colors[a] * 256 + colors[b]];
                    first = a;
                    second = b;
                }
            }
        }
        int low = colors[first];
        int high = colors[second];
        int64_t error = 0;
        for (int round = 0; round < 3; round++) {
            std::array<bool, BLOCK_PIXELS> isHigh {};
            for (int i = 0; i < colorCount; i++) {
                isHigh[i] = distance[colors[i] * 256 + high] < distance[colors[i] * 256 + low];
            }
            int64_t lowError;
            int64_t highError;
            const int newLow = bestColor(isHigh, false, lowError);
            const int newHigh = bestColor(isHigh, true, highError);
            if (newLow == low && newHigh == high) {
                break;
            }
            low = newLow;
            high = newHigh;
        }
        // the order of the colors does not matter, so always use the same one to get fewer different pairs
        if (low > high) {
            std::swap(low, high);
        }
        uint16_t mask = 0;
        for (int i = 0; i < BLOCK_PIXELS; i++) {
            const int lowDistance = distance[target[i] * 256 + low];
            const int highDistance = distance[target[i] * 256 + high];
            if (highDistance < lowDistance) {
                mask |= 1 << i;
            }
            error += std::min(lowDistance, highDistance);
        }
        // the palette can hold a color twice, then one of them may be unused
        if (mask != 0x0000 && mask != 0xFFFF) {
            if (mask == INVERTED_MASK) {
                mask = static_cast<uint16_t>(~mask);
                std::swap(low, high);
            }
            Block block {};
            block.type = TwoColors;
            block.value = static_cast<uint16_t>(low | (high << 8));
            block.mask = mask;
            consider(block, static_cast<double>(error), 1 + this->valueCost(PairTree, block.value) + this->valueCost(MaskTree, mask));
        }
    }

    Block block {};
    block.type = Full;
    double bits = 1;
    for (int row = 0; row < BLOCK_SIZE; row++) {
        const uint8_t *line = target + row * BLOCK_SIZE;
        // the right half of a line comes first
        block.pixels[row * 2] = static_cast<uint16_t>(line[2] | (line[3] << 8));
        block.pixels[row * 2 + 1] = static_cast<uint16_t>(line[0] | (line[1] << 8));
        bits += this->valueCost(PixelsTree, block.pixels[row * 2]) + this->valueCost(PixelsTree, block.pixels[row * 2 + 1]);
    }
    consider(block, 0, bits);
    return best;
}

void Encoder::addToken(Tree tree, uint16_t value)
{
    Recent &last = this->recent[tree];
    uint16_t token = value;
    for (int i = 0; i < 3; i++) {
        if (last[i] == value) {
            token = tree == MaskTree ? MASK_MARKERS[i] : COLOR_MARKERS[i];
            break;
        }
    }
    // not moved to the front, but this is how the decoders do it
    if (last[0] != value) {
        last = { value, last[0], last[1] };
    }
    this->counts[tree][token]++;
    this->totals[tree]++;
    this->tokens.push_back((static_cast<uint32_t>(tree) << 16) | token);
}

bool Encoder::addFrame(const uint8_t *pixels, const Palette &palette, double lambda)
{
    Frame frame;
    frame.palette = this->encodePalette(palette);
    if (!frame.palette.isEmpty()) {
        this->currentPalette = palette;
        this->updateDistances(palette);
    }

    this->recent = {};
    this->tokens.clear();

    const int blocksPerLine = this->width / BLOCK_SIZE;
    const int blockCount = blocksPerLine * (this->height / BLOCK_SIZE);
    const auto pixelOffset = [&](int block, int row) {
        return static_cast<size_t>(block / blocksPerLine * BLOCK_SIZE + row) * this->width + block % blocksPerLine * BLOCK_SIZE;
    };

    // the type of a run of blocks comes before its blocks, so they are written once the run ends
    std::vector<Block> run;
    const auto writeRun = [&]() {
        size_t done = 0;
        while (done < run.size()) {
            int length = RUN_LENGTHS - 1;
            while (runLength(length) > static_cast<int>(run.size() - done)) {
                length--;
            }
            const Block &first = run[done];
            this->addToken(TypeTree, static_cast<uint16_t>(first.type | (length << 2) | (first.type == Fill ? first.value << 8 : 0)));
            for (int i = 0; i < runLength(length); i++) {
                const Block &block = run[done + i];
                if (block.type == TwoColors) {
                    this->addToken(PairTree, block.value);
                    this->addToken(MaskTree, block.mask);
                } else if (block.type == Full) {
                    for (uint16_t pair : block.pixels) {
                        this->addToken(PixelsTree, pair);
                    }
                }
            }
            done += runLength(length);
        }
        run.clear();
    };

    for (int i = 0; i < blockCount; i++) {
        std::array<uint8_t, BLOCK_PIXELS> target;
        std::array<uint8_t, BLOCK_PIXELS> previous;
        for (int row = 0; row < BLOCK_SIZE; row++) {
            memcpy(&target[row * BLOCK_SIZE], pixels + pixelOffset(i, row), BLOCK_SIZE);
            memcpy(&previous[row * BLOCK_SIZE], &this->picture[pixelOffset(i, row)], BLOCK_SIZE);
        }
        const Block block = this->chooseBlock(target.data(), previous.data(), lambda);

        // draw it like the decoder, the next frame builds on it
        if (block.type != Skip) {
            for (int p = 0; p < BLOCK_PIXELS; p++) {
                uint8_t color = target[p];
                if (block.type == Fill) {
                    color = static_cast<uint8_t>(block.value);
                } else if (block.type == TwoColors) {
                    color = static_cast<uint8_t>((block.mask >> p) & 1 ? block.value >> 8 : block.value & 0xFF);
                }
                this->picture[pixelOffset(i, p / BLOCK_SIZE) + p % BLOCK_SIZE] = color;
            }
        }

        if (!run.empty() && (run[0].type != block.type || (block.type == Fill && run[0].value != block.value))) {
            writeRun();
        }
        run.push_back(block);
    }
    writeRun();

    if (!this->tokenFile.isOpen() && !this->tokenFile.open()) {
        return false;
    }
    frame.tokensOffset = this->tokenFile.pos();
    frame.tokenCount = static_cast<qint64>(this->tokens.size());
    const qint64 size = frame.tokenCount * static_cast<qint64>(sizeof(uint32_t));
    if (this->tokenFile.write(reinterpret_cast<const char *>(this->tokens.data()), size) != size) {
        return false;
    }
    this->frames.push_back(frame);
    return true;
}

// The sound of a frame, empty if there is none left
QByteArray Encoder::encodeSound(int frame) const
{
    if (this->sound.channels == 0) {
        return {};
    }
    const int channels = this->sound.channels;
    const int64_t available = static_cast<int64_t>(this->sound.samples.size()) / channels;
    // The sound runs a second ahead of the picture, like in the videos of the game, so it doesn't stutter when a frame is
    // late. The decoder of DevilutionX also relies on no frame having more sound than the first one.
    const auto position = [&](int64_t index) {
        const int64_t end = index == 0 ? 0 : index * this->sound.sampleRate / this->fps + this->sound.sampleRate;
        return std::min(end, available);
    };
    const int64_t start = position(frame);
    const int64_t count = position(frame + 1) - start;
    if (count <= 0) {
        return {};
    }
    const int16_t *samples = &this->sound.samples[start * channels];

    // each sample is stored as the difference to the one before it, with a tree for each half of it per channel
    std::vector<std::vector<uint64_t>> byteCounts(static_cast<size_t>(channels) * 2, std::vector<uint64_t>(256));
    const auto difference = [&](int64_t i) {
        return static_cast<uint16_t>(samples[i] - samples[i - channels]);
    };
    for (int64_t i = channels; i < count * channels; i++) {
        const size_t tree = static_cast<size_t>(i % channels) * 2;
        byteCounts[tree][difference(i) & 0xFF]++;
        byteCounts[tree + 1][difference(i) >> 8]++;
    }
    std::vector<HuffmanTree> trees;
    for (std::vector<uint64_t> &treeCounts : byteCounts) {
        // a single sample has no differences, but the trees have to be there
        if (count == 1) {
            treeCounts[0] = 1;
        }
        trees.push_back(byteTree(treeCounts));
    }

    BitWriter bits;
    bits.write(static_cast<uint64_t>(count) * channels * 2, 32);
    bits.write(1, 1);
    bits.write(channels == 2 ? 1 : 0, 1);
    bits.write(1, 1);
    for (const HuffmanTree &tree : trees) {
        writeByteTree(bits, tree);
    }
    for (int channel = channels - 1; channel >= 0; channel--) {
        const uint16_t sample = static_cast<uint16_t>(samples[channel]);
        bits.write(sample >> 8, 8);
        bits.write(sample & 0xFF, 8);
    }
    for (int64_t i = channels; i < count * channels; i++) {
        const size_t tree = static_cast<size_t>(i % channels) * 2;
        trees[tree].writeCode(bits, difference(i) & 0xFF);
        trees[tree + 1].writeCode(bits, difference(i) >> 8);
    }
    const QByteArray data = bits.finish();
    QByteArray chunk;
    append32(chunk, static_cast<uint32_t>(data.size()) + 4);
    return chunk + data;
}

bool Encoder::write(QIODevice &output, QString &error)
{
    std::vector<HuffmanTree> trees;
    for (const std::vector<uint32_t> &treeCounts : this->counts) {
        trees.emplace_back(std::vector<uint64_t>(treeCounts.begin(), treeCounts.end()));
    }
    BitWriter treeBits;
    for (int tree = 0; tree < TreeCount; tree++) {
        writeValueTree(treeBits, trees[tree], tree == MaskTree ? MASK_MARKERS : COLOR_MARKERS);
    }
    const QByteArray treeData = treeBits.finish();

    // the sizes of the frames come before them
    QByteArray sizes;
    QByteArray flags;
    const auto writeHeader = [&]() {
        const bool hasSound = this->sound.channels != 0;
        const uint32_t soundBuffer = hasSound ? static_cast<uint32_t>(std::min<uint64_t>(this->sound.samples.size(), static_cast<uint64_t>(this->sound.sampleRate / this->fps + this->sound.sampleRate) * this->sound.channels) * 2) : 0;
        QByteArray header("SMK2");
        append32(header, this->width);
        append32(header, this->height);
        append32(header, static_cast<uint32_t>(this->frames.size()));
        // The length of a frame in 10 microseconds, as a negative number. It is rounded down, as DevilutionX rounds the frames
        // per second it gets from it down too.
        append32(header, static_cast<uint32_t>(-(100000 / this->fps)));
        append32(header, 0);
        for (int track = 0; track < AUDIO_TRACKS; track++) {
            append32(header, track == 0 ? soundBuffer : 0);
        }
        append32(header, static_cast<uint32_t>(treeData.size()));
        for (const HuffmanTree &tree : trees) {
            append32(header, treeMemory(tree));
        }
        for (int track = 0; track < AUDIO_TRACKS; track++) {
            append32(header, track == 0 && hasSound ? AUDIO_COMPRESSED | AUDIO_PRESENT | AUDIO_16BIT | (this->sound.channels == 2 ? AUDIO_STEREO : 0) | static_cast<uint32_t>(this->sound.sampleRate) : 0);
        }
        append32(header, 0);
        header += sizes;
        header += flags;
        return output.write(header) == header.size();
    };
    const auto outputFailed = [&]() {
        error = output.errorString();
        return false;
    };

    sizes = QByteArray(static_cast<int>(this->frames.size()) * 4, '\0');
    flags = QByteArray(static_cast<int>(this->frames.size()), '\0');
    if (!writeHeader() || output.write(treeData) != treeData.size()) {
        return outputFailed();
    }
    sizes.clear();
    flags.clear();

    for (size_t i = 0; i < this->frames.size(); i++) {
        const Frame &frame = this->frames[i];
        this->tokens.resize(static_cast<size_t>(frame.tokenCount));
        const qint64 size = frame.tokenCount * static_cast<qint64>(sizeof(uint32_t));
        if (!this->tokenFile.seek(frame.tokensOffset) || this->tokenFile.read(reinterpret_cast<char *>(this->tokens.data()), size) != size) {
            error = this->tokenFile.errorString();
            return false;
        }
        BitWriter bits;
        for (uint32_t token : this->tokens) {
            trees[token >> 16].writeCode(bits, token & 0xFFFF);
        }
        const QByteArray soundData = this->encodeSound(static_cast<int>(i));
        QByteArray video = bits.finish();
        // the decoders expect something to read, even if the whole frame needs no bits
        if (video.isEmpty()) {
            video = QByteArray(4, '\0');
        }
        const QByteArray data = frame.palette + soundData + video;
        append32(sizes, static_cast<uint32_t>(data.size()));
        flags.append(static_cast<char>((frame.palette.isEmpty() ? 0 : FRAME_PALETTE) | (soundData.isEmpty() ? 0 : FRAME_AUDIO)));
        if (output.write(data) != data.size()) {
            return outputFailed();
        }
    }

    if (!output.seek(0) || !writeHeader()) {
        return outputFailed();
    }
    return true;
}

} // namespace Smacker
