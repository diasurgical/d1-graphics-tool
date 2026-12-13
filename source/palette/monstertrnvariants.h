#pragma once

#include <QList>
#include <QString>

struct MonsterTrnVariant {
    QString name;
    QString baseTrnPath;   // empty = identity
    QString uniqueTrnPath; // empty = identity
};

/**
 * Look up the TRN variants that DevilutionX applies to the given monster graphics file.
 *
 * Reads monstdat.tsv (assetsSuffix -> trnFile) and unique_monstdat.tsv (type -> trn) from dataFolder.
 * TRN paths are resolved relative to the folder that contains the monster graphics tree
 * (the folder the assetsSuffix is relative to), variants whose TRN files are missing are skipped.
 */
QList<MonsterTrnVariant> findMonsterTrnVariants(const QString &graphicsFilePath, const QString &dataFolder);
