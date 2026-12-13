#include "d1specials.h"

#include <algorithm>

#include <QFile>
#include <QRegularExpression>
#include <QTextStream>

namespace {

// position of the subtiles of a tile in the dungeon grid
constexpr int SUBTILE_X[TILE_SIZE] = { 0, 1, 0, 1 };
constexpr int SUBTILE_Y[TILE_SIZE] = { 0, 0, 1, 1 };

} // namespace

D1Specials::D1Specials(QList<Entry> entries)
    : entries(std::move(entries))
{
    // the game assigns the frames drawn over other subtiles last, so they replace the frame of that subtile
    std::stable_sort(this->entries.begin(), this->entries.end(), [](const Entry &a, const Entry &b) {
        return (a.dx == 0 && a.dy == 0) && (b.dx != 0 || b.dy != 0);
    });
}

bool D1Specials::load(const QString &filePath, D1Specials &specials, QString &error)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        error = "Failed to open " + filePath;
        return false;
    }

    const QRegularExpression separator("[\\s,]+");
    QList<Entry> entries;
    QTextStream in(&file);
    int lineNumber = 0;
    while (!in.atEnd()) {
        lineNumber++;
        QString line = in.readLine();
        const int commentPos = line.indexOf('#');
        if (commentPos >= 0) {
            line.truncate(commentPos);
        }
        const QStringList fields = line.split(separator, Qt::SkipEmptyParts);
        if (fields.isEmpty()) {
            continue;
        }
        const QString location = QString("%1:%2: ").arg(filePath).arg(lineNumber);
        if (fields.count() != 2 && fields.count() != 4) {
            error = location + "expected '<subtile> <frame>' or '<subtile> <frame> <dx> <dy>'.";
            return false;
        }
        bool ok[4] = { true, true, true, true };
        const int values[4] = {
            fields[0].toInt(&ok[0]),
            fields[1].toInt(&ok[1]),
            fields.count() == 4 ? fields[2].toInt(&ok[2]) : 0,
            fields.count() == 4 ? fields[3].toInt(&ok[3]) : 0,
        };
        if (!ok[0] || !ok[1] || !ok[2] || !ok[3]) {
            error = location + "the entries must be whole numbers.";
            return false;
        }
        if (values[0] < 1 || values[0] > 0xFFFF || values[1] < 1) {
            error = location + "subtiles and frames are numbered from 1.";
            return false;
        }
        entries.append({ static_cast<quint16>(values[0] - 1), values[1] - 1, values[2], values[3] });
    }

    specials = D1Specials(entries);
    return true;
}

std::array<int, TILE_SIZE> D1Specials::tileFrames(const QList<quint16> &subtileIndices, int *droppedFrames) const
{
    std::array<int, TILE_SIZE> frames;
    frames.fill(-1);

    for (const Entry &entry : this->entries) {
        for (int i = 0; i < TILE_SIZE && i < subtileIndices.size(); i++) {
            if (subtileIndices[i] != entry.subtile) {
                continue;
            }
            const int x = SUBTILE_X[i] + entry.dx;
            const int y = SUBTILE_Y[i] + entry.dy;
            if (x >= 0 && x < TILE_WIDTH && y >= 0 && y < TILE_HEIGHT) {
                frames[y * TILE_WIDTH + x] = entry.frame;
            } else if (droppedFrames != nullptr) {
                (*droppedFrames)++;
            }
        }
    }

    return frames;
}
