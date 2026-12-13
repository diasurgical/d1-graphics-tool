#pragma once

#include <array>

#include <QImage>
#include <QList>
#include <QString>

#include "d1min.h"

#define TILE_WIDTH 2
#define TILE_HEIGHT 2
#define TILE_SIZE (TILE_WIDTH * TILE_HEIGHT)

// Images drawn over the subtiles of a tile (in the order of the subtiles), aligned to the bottom of the subtile
using TileOverlays = std::array<QImage, TILE_SIZE>;

class D1Til : public QObject {
    Q_OBJECT

public:
    D1Til() = default;
    ~D1Til() = default;

    bool load(QString filePath, D1Min *min);
    bool save(const QString &gfxPath);

    QImage getTileImage(int tileIndex, const TileOverlays &overlays = {});
    QImage getFlatTileImage(int tileIndex, const TileOverlays &overlays = {});
    void insertTile(int tileIndex, const QList<quint16> &subtileIndices);
    void createTile();
    void removeTile(int tileIndex);

    bool isModified() const;
    QString getFilePath();
    int getTileCount();
    QList<quint16> &getSubtileIndices(int tileIndex);

private:
    bool modified;
    QString tilFilePath;
    D1Min *min = nullptr;
    QList<QList<quint16>> subtileIndices;
};
