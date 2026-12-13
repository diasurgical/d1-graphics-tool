#pragma once

#include <array>

#include <QList>
#include <QString>

#include "d1til.h"

// The frames of the special CEL of a level (e.g. l1s.cel) that the game draws over some of the subtiles,
// like the arches of the doorways, or the tree tops in town.
class D1Specials {
public:
    // width of the frames of the special CELs, the CEL format does not store it
    static constexpr int FRAME_WIDTH = 64;

    struct Entry {
        // the subtile that triggers the special frame (0-based)
        quint16 subtile;
        // the special frame (0-based)
        int frame;
        // position of the subtile the frame is drawn over, relative to the triggering subtile in the dungeon grid
        int dx = 0;
        int dy = 0;
    };

    D1Specials() = default;
    explicit D1Specials(QList<Entry> entries);

    // The special frames the game draws on a tileset, found by the name of its CEL file (town.cel, l1.cel, l2.cel or
    // l5.cel). Returns false if the game draws none on it.
    static bool forTileset(const QString &celFilePath, D1Specials &specials);
    // Read a map of the special frames from a text file, one '<subtile> <frame> [<dx> <dy>]' entry per line
    // (1-based numbers, as shown by the GUI). Returns false and sets error on failure.
    static bool load(const QString &filePath, D1Specials &specials, QString &error);

    // The special frame (0-based, -1 for none) drawn over each subtile of a tile, in the order of the subtiles of the
    // tile. Frames that land on a neighbouring tile are left out, their number is added to droppedFrames.
    std::array<int, TILE_SIZE> tileFrames(const QList<quint16> &subtileIndices, int *droppedFrames = nullptr) const;

private:
    QList<Entry> entries;
};
