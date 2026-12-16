#include "smackerconverter.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <utility>
#include <vector>

#include <QCollator>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QPainter>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtEndian>

#include "smackerencoder.h"
#include "videopalette.h"

namespace Smacker {

namespace {

using Convert::fail;

QString ffmpegPath(const QString &reason)
{
    const QString path = QStandardPaths::findExecutable("ffmpeg");
    if (path.isEmpty()) {
        fail(reason + " needs FFmpeg (https://ffmpeg.org), which was not found in the PATH.");
    }
    return path;
}

// The last line FFmpeg printed, which is what went wrong
QString lastLine(const QByteArray &output)
{
    const QStringList lines = QString::fromLocal8Bit(output).trimmed().split('\n');
    return lines.last().trimmed();
}

// The frames of the input, which are read several times
class FrameSource {
public:
    virtual ~FrameSource() = default;

    // Go to the first frame
    virtual void start() = 0;
    // Returns false after the last frame
    virtual bool next(QImage &image) = 0;
};

class FolderSource : public FrameSource {
public:
    explicit FolderSource(const QString &folder)
    {
        for (const QFileInfo &file : QDir(folder).entryInfoList(QDir::Files)) {
            if (Convert::isReadableImage(file.filePath())) {
                this->files.append(file.filePath());
            }
        }
        if (this->files.isEmpty()) {
            fail("No images found in " + folder);
        }
        QCollator collator;
        collator.setNumericMode(true);
        collator.setCaseSensitivity(Qt::CaseInsensitive);
        std::sort(this->files.begin(), this->files.end(), [&collator](const QString &a, const QString &b) { return collator.compare(a, b) < 0; });
    }

    void start() override
    {
        this->index = 0;
    }

    bool next(QImage &image) override
    {
        if (this->index >= this->files.count()) {
            return false;
        }
        const QString &path = this->files[this->index++];
        image = Convert::readImages(path).first();
        if (this->size.isEmpty()) {
            this->size = image.size();
        } else if (image.size() != this->size) {
            fail(QString("%1 is %2x%3 pixels, but the first frame is %4x%5.").arg(path).arg(image.width()).arg(image.height()).arg(this->size.width()).arg(this->size.height()));
        }
        return true;
    }

private:
    QStringList files;
    QSize size;
    int index = 0;
};

// Reads the frames of a video from FFmpeg, as a stream of uncompressed images (PPM)
class VideoSource : public FrameSource {
public:
    VideoSource(const QString &path, int fps)
        : path(path)
        , fps(fps)
        , program(ffmpegPath("Reading a video"))
    {
    }

    ~VideoSource() override
    {
        this->stop();
    }

    void start() override
    {
        this->stop();
        this->process = std::make_unique<QProcess>();
        this->process->start(this->program,
            { "-nostdin", "-v", "error", "-i", QFileInfo(this->path).absoluteFilePath(), "-map", "0:v:0",
                // videos can have pixels that are not square
                "-vf", QString("fps=%1,scale=round(iw*sar):ih").arg(this->fps),
                "-f", "image2pipe", "-c:v", "ppm", "-" });
        if (!this->process->waitForStarted()) {
            fail("Failed to run FFmpeg: " + this->process->errorString());
        }
    }

    bool next(QImage &image) override
    {
        // P6 <width> <height> <maximum value>, each on a line or separated by a space
        QByteArray header;
        for (int separators = 0; separators < 4;) {
            char c;
            if (!this->waitForBytes(1)) {
                this->checkFinished(!header.isEmpty());
                return false;
            }
            this->process->getChar(&c);
            header.append(c);
            if (c == ' ' || c == '\n') {
                separators++;
            }
        }
        const QList<QByteArray> fields = header.simplified().split(' ');
        const int width = fields.value(1).toInt();
        const int height = fields.value(2).toInt();
        if (fields.value(0) != "P6" || width <= 0 || height <= 0 || fields.value(3) != "255") {
            fail("Failed to read the frames from FFmpeg.");
        }
        const qint64 size = static_cast<qint64>(width) * height * 3;
        if (!this->waitForBytes(size)) {
            this->checkFinished(true);
            return false;
        }
        const QByteArray pixels = this->process->read(size);
        image = QImage(reinterpret_cast<const uchar *>(pixels.constData()), width, height, width * 3, QImage::Format_RGB888).convertToFormat(QImage::Format_RGB32);
        return true;
    }

private:
    bool waitForBytes(qint64 count)
    {
        while (this->process->bytesAvailable() < count) {
            if (!this->process->waitForReadyRead(-1)) {
                return this->process->bytesAvailable() >= count;
            }
        }
        return true;
    }

    void checkFinished(bool incomplete)
    {
        this->process->waitForFinished(-1);
        if (incomplete || this->process->exitStatus() != QProcess::NormalExit || this->process->exitCode() != 0) {
            fail("FFmpeg failed to read " + this->path + ": " + lastLine(this->process->readAllStandardError()));
        }
    }

    void stop()
    {
        if (this->process != nullptr && this->process->state() != QProcess::NotRunning) {
            this->process->kill();
            this->process->waitForFinished();
        }
    }

    QString path;
    int fps;
    QString program;
    std::unique_ptr<QProcess> process;
};

// Read a WAV file with PCM or floating point samples, returns false for other files
bool readWav(const QString &path, Sound &sound)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        fail("Failed to open " + path + ": " + file.errorString());
    }
    const QByteArray data = file.readAll();
    if (data.size() < 12 || !data.startsWith("RIFF") || data.mid(8, 4) != "WAVE") {
        return false;
    }
    const uchar *bytes = reinterpret_cast<const uchar *>(data.constData());

    constexpr int FORMAT_PCM = 1;
    constexpr int FORMAT_FLOAT = 3;
    constexpr int FORMAT_EXTENSIBLE = 0xFFFE;
    int format = 0;
    int channels = 0;
    int sampleRate = 0;
    int bits = 0;
    for (qint64 pos = 12; pos + 8 <= data.size();) {
        const QByteArray id = data.mid(static_cast<int>(pos), 4);
        // programs that write to a pipe can't fill in the size
        const qint64 size = std::min<qint64>(qFromLittleEndian<quint32>(bytes + pos + 4), data.size() - pos - 8);
        const uchar *chunk = bytes + pos + 8;
        if (id == "fmt " && size >= 16) {
            format = qFromLittleEndian<quint16>(chunk);
            channels = qFromLittleEndian<quint16>(chunk + 2);
            sampleRate = static_cast<int>(qFromLittleEndian<quint32>(chunk + 4));
            bits = qFromLittleEndian<quint16>(chunk + 14);
            if (format == FORMAT_EXTENSIBLE && size >= 26) {
                format = qFromLittleEndian<quint16>(chunk + 24);
            }
        } else if (id == "data") {
            const bool known = (format == FORMAT_PCM && (bits == 8 || bits == 16 || bits == 24 || bits == 32)) || (format == FORMAT_FLOAT && bits == 32);
            if (!known || channels < 1 || channels > 2 || sampleRate <= 0) {
                return false;
            }
            const int bytesPerSample = bits / 8;
            const qint64 count = size / (bytesPerSample * channels) * channels;
            sound.channels = channels;
            sound.sampleRate = sampleRate;
            sound.samples.resize(static_cast<size_t>(count));
            for (qint64 i = 0; i < count; i++) {
                const uchar *sample = chunk + i * bytesPerSample;
                if (format == FORMAT_FLOAT) {
                    const quint32 raw = qFromLittleEndian<quint32>(sample);
                    float value;
                    memcpy(&value, &raw, sizeof(value));
                    sound.samples[i] = static_cast<int16_t>(std::lround(std::clamp(value, -1.0F, 1.0F) * 32767));
                } else if (bits == 8) {
                    sound.samples[i] = static_cast<int16_t>((sample[0] - 128) * 256);
                } else {
                    // the upper 16 bits
                    sound.samples[i] = qFromLittleEndian<qint16>(sample + bytesPerSample - 2);
                }
            }
            return true;
        }
        pos += 8 + size + (size & 1);
    }
    return false;
}

// Let FFmpeg convert the sound of a file to a WAV. Returns false if the file has no sound.
bool readSoundWithFFmpeg(const QString &path, Sound &sound)
{
    QTemporaryDir folder;
    if (!folder.isValid()) {
        fail("Failed to create a temporary folder: " + folder.errorString());
    }
    const QString wavPath = folder.filePath("sound.wav");
    QProcess process;
    process.start(ffmpegPath("Reading the sound of " + path),
        { "-nostdin", "-v", "error", "-i", QFileInfo(path).absoluteFilePath(), "-map", "0:a:0",
            // surround sound is mixed down to stereo
            "-af", "aformat=channel_layouts=mono|stereo",
            "-c:a", "pcm_s16le", "-y", wavPath });
    if (!process.waitForStarted()) {
        fail("Failed to run FFmpeg: " + process.errorString());
    }
    process.waitForFinished(-1);
    const QByteArray errors = process.readAllStandardError();
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        if (errors.contains("matches no streams")) {
            return false;
        }
        fail("FFmpeg failed to read the sound of " + path + ": " + lastLine(errors));
    }
    return readWav(wavPath, sound);
}

Sound readSound(const Options &options, bool isVideo)
{
    Sound sound;
    if (options.noSound) {
        return sound;
    }
    if (!options.soundPath.isEmpty()) {
        if (!QFileInfo(options.soundPath).isFile()) {
            fail("File not found: " + options.soundPath);
        }
        if (!readWav(options.soundPath, sound) && !readSoundWithFFmpeg(options.soundPath, sound)) {
            fail("There is no sound in " + options.soundPath);
        }
    } else if (isVideo) {
        readSoundWithFFmpeg(options.input, sound);
    }
    if (sound.samples.empty()) {
        return Sound();
    }
    return sound;
}

// Brings the frames to the size of the video, in Format_RGB32
class Framer {
public:
    Framer(const QSize &inputSize, const QSize &wantedSize)
    {
        // the size has to be a multiple of the size of the blocks
        const auto toBlocks = [](double length) { return std::max(1, static_cast<int>(std::lround(length / BLOCK_SIZE))) * BLOCK_SIZE; };
        if (!wantedSize.isEmpty()) {
            this->size = wantedSize;
            this->pictureSize = inputSize.scaled(wantedSize, Qt::KeepAspectRatio);
            // no border for a difference in shape that only comes from rounding
            if (std::abs(this->pictureSize.width() - wantedSize.width()) < BLOCK_SIZE && std::abs(this->pictureSize.height() - wantedSize.height()) < BLOCK_SIZE) {
                this->pictureSize = wantedSize;
            }
        } else if (inputSize.width() > DEFAULT_MAX_SIZE.width() || inputSize.height() > DEFAULT_MAX_SIZE.height()) {
            const double scale = std::min(static_cast<double>(DEFAULT_MAX_SIZE.width()) / inputSize.width(), static_cast<double>(DEFAULT_MAX_SIZE.height()) / inputSize.height());
            this->size = QSize(toBlocks(inputSize.width() * scale), toBlocks(inputSize.height() * scale));
            this->pictureSize = this->size;
        } else {
            // keep the pixels as they are, with a black border of up to 3 pixels
            this->size = QSize((inputSize.width() + BLOCK_SIZE - 1) / BLOCK_SIZE * BLOCK_SIZE, (inputSize.height() + BLOCK_SIZE - 1) / BLOCK_SIZE * BLOCK_SIZE);
            this->pictureSize = inputSize;
        }
    }

    QSize outputSize() const
    {
        return this->size;
    }

    QImage frame(const QImage &image) const
    {
        const QImage scaled = image.size() == this->pictureSize ? image : image.scaled(this->pictureSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        if (scaled.format() == QImage::Format_RGB32 && scaled.size() == this->size) {
            return scaled;
        }
        // also removes the transparency
        QImage result(this->size, QImage::Format_RGB32);
        result.fill(Qt::black);
        QPainter painter(&result);
        painter.drawImage((this->size.width() - scaled.width()) / 2, (this->size.height() - scaled.height()) / 2, scaled);
        return result;
    }

private:
    QSize size;
    QSize pictureSize;
};

// Finds the first frames of the scenes, where the video can change to another palette without it being noticed
class SceneDetector {
public:
    bool isCut(const QImage &image)
    {
        std::vector<int> current = averages(image);
        if (this->previous.empty()) {
            this->previous = std::move(current);
            return false;
        }
        double difference = 0;
        for (size_t i = 0; i < current.size(); i++) {
            difference += std::abs(current[i] - this->previous[i]);
        }
        difference /= static_cast<double>(current.size());
        this->previous = std::move(current);

        // a cut changes the picture a lot more than the movement before it
        const bool cut = difference > MIN_DIFFERENCE && difference > this->movement * MIN_RATIO;
        // the difference of the cut itself says nothing about the movement of the new scene
        this->movement = cut ? 0 : this->movement * 0.75 + difference * 0.25;
        return cut;
    }

private:
    static constexpr double MIN_DIFFERENCE = 8;
    static constexpr double MIN_RATIO = 4;
    static constexpr int COLUMNS = 16;
    static constexpr int ROWS = 12;

    // The average colors of the parts of the picture
    static std::vector<int> averages(const QImage &image)
    {
        std::vector<int> result;
        result.reserve(static_cast<size_t>(COLUMNS * ROWS * 3));
        for (int row = 0; row < ROWS; row++) {
            for (int column = 0; column < COLUMNS; column++) {
                const int left = column * image.width() / COLUMNS;
                const int right = std::max(left + 1, (column + 1) * image.width() / COLUMNS);
                const int top = row * image.height() / ROWS;
                const int bottom = std::max(top + 1, (row + 1) * image.height() / ROWS);
                int red = 0;
                int green = 0;
                int blue = 0;
                for (int y = top; y < bottom; y++) {
                    const QRgb *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
                    for (int x = left; x < right; x++) {
                        red += qRed(line[x]);
                        green += qGreen(line[x]);
                        blue += qBlue(line[x]);
                    }
                }
                const int count = (right - left) * (bottom - top);
                result.push_back(red / count);
                result.push_back(green / count);
                result.push_back(blue / count);
            }
        }
        return result;
    }

    std::vector<int> previous;
    double movement = 0;
};

// A part of the video with a palette of its own
struct Scene {
    int firstFrame;
    Palette palette;
};

// How much the picture may differ to save a bit, see Encoder::addFrame
double lambdaFor(int quality)
{
    const double loss = (100 - quality) / 25.0;
    return 18 * loss * loss;
}

} // namespace

Result convert(const Options &options, Convert::Log &log)
{
    const QFileInfo input(options.input);
    if (!input.exists()) {
        fail("File not found: " + options.input);
    }
    if (options.size.isValid() && (options.size.width() % BLOCK_SIZE != 0 || options.size.height() % BLOCK_SIZE != 0)) {
        fail("The width and the height of a Smacker video must be multiples of 4.");
    }
    const bool isVideo = !input.isDir();
    // opened up front, so a long conversion does not fail at the end
    QDir().mkpath(QFileInfo(options.output).absolutePath());
    QSaveFile file(options.output);
    if (!file.open(QIODevice::WriteOnly)) {
        fail("Failed to open " + options.output + " for writing: " + file.errorString());
    }

    Sound sound = readSound(options, isVideo);

    std::unique_ptr<FrameSource> source;
    if (isVideo) {
        source = std::make_unique<VideoSource>(options.input, options.fps);
    } else {
        source = std::make_unique<FolderSource>(options.input);
    }

    // first find the scenes and make their palettes
    std::unique_ptr<Framer> framer;
    std::vector<Scene> scenes;
    int frameCount = 0;
    {
        SceneDetector detector;
        ColorHistogram histogram;
        int firstFrame = 0;
        QImage image;
        source->start();
        while (source->next(image)) {
            if (framer == nullptr) {
                framer = std::make_unique<Framer>(image.size(), options.size);
            }
            const QImage frame = framer->frame(image);
            if (detector.isCut(frame)) {
                scenes.push_back({ firstFrame, histogram.makePalette() });
                histogram.clear();
                firstFrame = frameCount;
            }
            histogram.add(frame);
            frameCount++;
            if (!log.progress(frameCount, 0)) {
                throw Convert::Canceled();
            }
        }
        if (frameCount == 0) {
            fail("There are no frames in " + options.input);
        }
        scenes.push_back({ firstFrame, histogram.makePalette() });
    }

    const double videoSeconds = static_cast<double>(frameCount) / options.fps;
    if (sound.channels != 0) {
        const double soundSeconds = static_cast<double>(sound.samples.size()) / sound.channels / sound.sampleRate;
        if (soundSeconds > videoSeconds + 0.5) {
            log.warn(QString("The sound is %1 seconds long, but the video only %2. The rest of the sound is left out.").arg(soundSeconds, 0, 'f', 1).arg(videoSeconds, 0, 'f', 1));
        }
        const size_t maxSamples = static_cast<size_t>(static_cast<int64_t>(frameCount) * sound.sampleRate / options.fps) * sound.channels;
        if (sound.samples.size() > maxSamples) {
            sound.samples.resize(maxSamples);
        }
        // the decoder of DevilutionX fails on a sound of only a few bytes
        sound.samples.resize(std::max(sound.samples.size(), std::min(maxSamples, static_cast<size_t>(sound.sampleRate / options.fps) * sound.channels)));
    }

    Result result;
    result.size = framer->outputSize();
    result.frames = frameCount;
    result.palettes = static_cast<int>(scenes.size());
    result.sampleRate = sound.sampleRate;
    result.channels = sound.channels;

    Encoder encoder(result.size.width(), result.size.height(), options.fps, std::move(sound));
    ColorMapper mapper(options.dither);
    const double lambda = lambdaFor(options.quality);
    size_t scene = 0;
    QImage image;
    source->start();
    for (int i = 0; i < frameCount; i++) {
        if (!source->next(image)) {
            fail("Failed to read the frames of " + options.input + " a second time.");
        }
        if (scene < scenes.size() && scenes[scene].firstFrame == i) {
            mapper.setPalette(scenes[scene].palette);
            scene++;
        }
        const std::vector<uint8_t> pixels = mapper.map(framer->frame(image));
        if (!encoder.addFrame(pixels.data(), scenes[scene - 1].palette, lambda)) {
            fail("Failed to write a temporary file.");
        }
        if (!log.progress(i + 1, frameCount)) {
            throw Convert::Canceled();
        }
    }

    QString error;
    if (!encoder.write(file, error)) {
        fail("Failed to write " + options.output + ": " + error);
    }
    result.fileSize = file.size();
    if (!file.commit()) {
        fail("Failed to write " + options.output + ": " + file.errorString());
    }
    return result;
}

} // namespace Smacker
