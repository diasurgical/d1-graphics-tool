#pragma once

#include <QList>
#include <QString>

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
 * Look up the TRN variants that DevilutionX applies to the given monster graphics file.
 *
 * Reads monstdat.tsv (assetsSuffix -> trnFile) and unique_monstdat.tsv (type -> trn) from dataFolder.
 * TRN paths are resolved relative to the folder that contains the monster graphics tree
 * (the folder the assetsSuffix is relative to), variants whose TRN files are missing are skipped.
 */
QList<MonsterTrnVariant> findMonsterTrnVariants(const QString &graphicsFilePath, const QString &dataFolder);
