#include "d1til.h"

#include <QBuffer>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QPainter>

bool D1Til::load(QString filePath, D1Min *m)
{
    // prepare file data source
    QFile file;
    // done by the caller
    // if (!params.tilFilePath.isEmpty()) {
    //    filePath = params.tilFilePath;
    // }
    if (!filePath.isEmpty()) {
        file.setFileName(filePath);
        if (!file.open(QIODevice::ReadOnly)) {
            return false;
        }
    }

    QByteArray fileData = file.readAll();
    QBuffer fileBuffer(&fileData);

    if (!fileBuffer.open(QIODevice::ReadOnly)) {
        return false;
    }

    // File size check
    auto fileSize = file.size();
    if (fileSize % (2 * TILE_SIZE) != 0) {
        qDebug() << "Invalid til-file.";
        return false;
    }

    this->min = m;

    int tileCount = fileSize / (2 * TILE_SIZE);

    // Read TIL binary data
    QDataStream in(&fileBuffer);
    in.setByteOrder(QDataStream::LittleEndian);

    this->subtileIndices.clear();
    for (int i = 0; i < tileCount; i++) {
        QList<quint16> subtileIndicesList;
        for (int j = 0; j < TILE_SIZE; j++) {
            quint16 readWord;
            in >> readWord;
            subtileIndicesList.append(readWord);
        }
        this->subtileIndices.append(subtileIndicesList);
    }

    this->tilFilePath = filePath;
    this->modified = false;

    return true;
}

bool D1Til::save(const QString &gfxPath)
{
    QString filePath = gfxPath;
    filePath.chop(3);
    filePath += "til";

    QFile outFile = QFile(filePath);
    if (!outFile.open(QIODevice::WriteOnly | QFile::Truncate)) {
        QMessageBox::critical(nullptr, "Error", "Failed open file: " + filePath);
        return false;
    }

    // write to file
    QDataStream out(&outFile);
    out.setByteOrder(QDataStream::LittleEndian);
    for (int i = 0; i < this->subtileIndices.count(); i++) {
        QList<quint16> &subtileIndicesList = this->subtileIndices[i];
        for (int j = 0; j < TILE_SIZE; j++) {
            quint16 writeWord = subtileIndicesList[j];
            out << writeWord;
        }
    }

    this->tilFilePath = filePath;
    this->modified = false;

    return true;
}

namespace {

void drawSubtile(QPainter &painter, int x, int y, const QImage &subtile, const QImage &overlay)
{
    painter.drawImage(x, y, subtile);
    if (!overlay.isNull()) {
        painter.drawImage(x, y + subtile.height() - overlay.height(), overlay);
    }
}

} // namespace

QImage D1Til::getTileImage(int tileIndex, const TileOverlays &overlays)
{
    if (tileIndex < 0 || tileIndex >= this->subtileIndices.size())
        return QImage();

    unsigned subtileWidth = this->min->getSubtileWidth() * MICRO_WIDTH;
    unsigned subtileHeight = this->min->getSubtileHeight() * MICRO_HEIGHT;
    // assert(TILE_WIDTH == 2 &&  TILE_HEIGHT == 2);
    unsigned subtileShiftY = subtileWidth / 4;
    QImage tile = QImage(subtileWidth * 2,
        subtileHeight + 2 * subtileShiftY, QImage::Format_ARGB32);
    tile.fill(Qt::transparent);
    QPainter tilePainter(&tile);
    //      0
    //    2   1
    //      3
    const QList<quint16> &indices = this->subtileIndices.at(tileIndex);
    drawSubtile(tilePainter, subtileWidth / 2, 0, this->min->getSubtileImage(indices.at(0)), overlays[0]);
    drawSubtile(tilePainter, subtileWidth, subtileShiftY, this->min->getSubtileImage(indices.at(1)), overlays[1]);
    drawSubtile(tilePainter, 0, subtileShiftY, this->min->getSubtileImage(indices.at(2)), overlays[2]);
    drawSubtile(tilePainter, subtileWidth / 2, 2 * subtileShiftY, this->min->getSubtileImage(indices.at(3)), overlays[3]);

    tilePainter.end();
    return tile;
}

QImage D1Til::getFlatTileImage(int tileIndex, const TileOverlays &overlays)
{
    if (tileIndex < 0 || tileIndex >= this->subtileIndices.size())
        return QImage();

    unsigned subtileWidth = this->min->getSubtileWidth() * MICRO_WIDTH;
    unsigned subtileHeight = this->min->getSubtileHeight() * MICRO_HEIGHT;
    QImage tile = QImage(subtileWidth * TILE_SIZE, subtileHeight, QImage::Format_ARGB32);
    tile.fill(Qt::transparent);
    QPainter tilePainter(&tile);

    for (int i = 0; i < TILE_SIZE; i++) {
        drawSubtile(tilePainter, subtileWidth * i, 0,
            this->min->getSubtileImage(this->subtileIndices.at(tileIndex).at(i)), overlays[i]);
    }

    tilePainter.end();
    return tile;
}

bool D1Til::isModified() const
{
    return this->modified;
}

QString D1Til::getFilePath()
{
    return this->tilFilePath;
}

int D1Til::getTileCount()
{
    return this->subtileIndices.count();
}

QList<quint16> &D1Til::getSubtileIndices(int tileIndex)
{
    return const_cast<QList<quint16> &>(this->subtileIndices.at(tileIndex));
}

void D1Til::insertTile(int tileIndex, const QList<quint16> &subtileIndices)
{
    this->subtileIndices.insert(tileIndex, subtileIndices);
    this->modified = true;
}

void D1Til::createTile()
{
    QList<quint16> subtileIndices;

    for (int i = 0; i < TILE_SIZE; i++) {
        subtileIndices.append(0);
    }
    this->subtileIndices.append(subtileIndices);
    this->modified = true;
}

void D1Til::removeTile(int tileIndex)
{
    this->subtileIndices.removeAt(tileIndex);
    this->modified = true;
}
