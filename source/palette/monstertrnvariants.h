#pragma once

#include <QList>
#include <QString>

#include "gamedata/gamedata.h"

class GameFiles;

struct MonsterTrnVariant {
    QString name;
    QString baseTrnPath;   // empty = identity
    QString uniqueTrnPath; // empty = identity
};

/**
 * Resolve relativePath (with / separators) under baseDir, matching each path component case-insensitively, as the
 * files extracted from the MPQs can be in either case. Returns an empty string if it does not exist.
 */
QString resolvePath(const QString &baseDir, const QString &relativePath);

/**
 * Read the monster types and unique monsters from DevilutionX's monstdat.tsv (assetsSuffix -> trnFile) and
 * unique_monstdat.tsv (type -> trn) in dataFolder, with the paths made relative to the folder of the extracted MPQ like
 * in the game data. Returns false if dataFolder has no monstdat.tsv.
 */
bool readMonsterTsv(const QString &dataFolder, QList<GameData::Monster> &monsters, QList<GameData::UniqueMonster> &uniqueMonsters);

/**
 * Look up the TRN variants that the game applies to the given monster graphics file.
 *
 * TRN paths are resolved relative to the folder the sprite paths of the monsters are relative to (the folder of the
 * extracted MPQ), or else in gameFiles if given (see GameFiles::resolve). Variants whose TRN files are missing are
 * skipped.
 */
QList<MonsterTrnVariant> findMonsterTrnVariants(const QString &graphicsFilePath, const QList<GameData::Monster> &monsters, const QList<GameData::UniqueMonster> &uniqueMonsters, GameFiles *gameFiles = nullptr);
