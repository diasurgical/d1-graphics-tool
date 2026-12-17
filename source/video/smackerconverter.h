#pragma once

#include <QSize>
#include <QString>

#include "convert/convert.h"

// Conversion of videos and folders of frames to the Smacker videos of the game
namespace Smacker {

// The frame rate of the videos of the game
constexpr int DEFAULT_FPS = 15;
constexpr int MAX_FPS = 60;
constexpr int DEFAULT_VIDEO_QUALITY = 75;
// Larger pictures are scaled down to fit, the game scales the video to the screen anyway
constexpr QSize DEFAULT_MAX_SIZE = QSize(640, 480);

struct Options {
    // a video, or a folder with an image per frame
    QString input;
    QString output;
    // a sound file, empty to use the sound of the video
    QString soundPath;
    bool noSound = false;
    // the frame rate of the output, and that of the frames in a folder
    int fps = DEFAULT_FPS;
    // an empty size keeps the one of the input, up to DEFAULT_MAX_SIZE
    QSize size;
    // 1 to 100, 100 keeps every pixel
    int quality = DEFAULT_VIDEO_QUALITY;
    bool dither = true;
};

struct Result {
    QSize size;
    int frames = 0;
    int palettes = 0;
    // 0 without sound
    int sampleRate = 0;
    int channels = 0;
    qint64 fileSize = 0;
};

// Throws Convert::Error on failure. Videos, and sound that is not a PCM WAV file, are read with FFmpeg.
Result convert(const Options &options, Convert::Log &log);

} // namespace Smacker
