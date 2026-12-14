#include "monstertrnvariants.h"

#include <algorithm>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QTextStream>

#include "mpq/gamefiles.h"

namespace {

/** Maps from monster action to monster animation letter (see DevilutionX Animletter). */
constexpr const char *AnimLetters = "nwahds";

using TsvRow = QHash<QString, QString>;

QList<TsvRow> readTsv(const QString &path)
{
    QList<TsvRow> rows;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return rows;

    QTextStream in(&file);
    QStringList header;
    while (!in.atEnd()) {
        QString line = in.readLine();
        if (line.endsWith('\r'))
            line.chop(1);
        if (line.isEmpty())
            continue;

        QStringList fields = line.split('\t');
        if (header.isEmpty()) {
            header = fields;
            continue;
        }

        TsvRow row;
        for (int i = 0; i < header.size() && i < fields.size(); i++)
            row.insert(header[i], fields[i]);
        rows.append(row);
    }

    return rows;
}

QString findTsv(const QString &dataFolder, const QString &fileName)
{
    for (const char *subDir : { "", "/monsters", "/txtdata/monsters", "/assets/txtdata/monsters" }) {
        QString path = dataFolder + subDir + "/" + fileName;
        if (QFileInfo::exists(path))
            return path;
    }
    return QString();
}

QString normalizeAssetPath(const QString &path)
{
    QString result = path.trimmed();
    result.replace('\\', '/');
    return result;
}

} // namespace

QString resolvePath(const QString &baseDir, const QString &relativePath)
{
    QString path = baseDir;
    for (const QString &part : relativePath.split('/', Qt::SkipEmptyParts)) {
        QString candidate = path + "/" + part;
        if (QFileInfo::exists(candidate)) {
            path = candidate;
            continue;
        }

        const QStringList entries = QDir(path).entryList(QDir::AllEntries | QDir::NoDotAndDotDot);
        auto it = std::find_if(entries.begin(), entries.end(), [&part](const QString &entry) {
            return entry.compare(part, Qt::CaseInsensitive) == 0;
        });
        if (it == entries.end())
            return QString();
        path += "/" + *it;
    }
    return path;
}

bool readMonsterTsv(const QString &dataFolder, QList<GameData::Monster> &monsters, QList<GameData::UniqueMonster> &uniqueMonsters)
{
    monsters.clear();
    uniqueMonsters.clear();
    if (dataFolder.isEmpty())
        return false;

    QString monstDatPath = findTsv(dataFolder, "monstdat.tsv");
    if (monstDatPath.isEmpty())
        return false;

    // The paths in the TSV files are relative to the monsters folder, the unique TRNs to its monsters subfolder
    for (const TsvRow &row : readTsv(monstDatPath)) {
        QString suffix = normalizeAssetPath(row.value("assetsSuffix"));
        if (suffix.isEmpty())
            continue;
        QString trnFile = normalizeAssetPath(row.value("trnFile"));
        monsters.append({ row.value("_monster_id"), row.value("name"), "monsters/" + suffix, trnFile.isEmpty() ? QString() : "monsters/" + trnFile + ".trn" });
    }

    QString uniqueMonstDatPath = findTsv(dataFolder, "unique_monstdat.tsv");
    if (uniqueMonstDatPath.isEmpty())
        return true;

    for (const TsvRow &row : readTsv(uniqueMonstDatPath)) {
        QString trn = normalizeAssetPath(row.value("trn"));
        uniqueMonsters.append({ row.value("type"), row.value("name"), trn.isEmpty() ? QString() : "monsters/monsters/" + trn + ".trn" });
    }

    return true;
}

QList<MonsterTrnVariant> findMonsterTrnVariants(const QString &graphicsFilePath, const QList<GameData::Monster> &monsters, const QList<GameData::UniqueMonster> &uniqueMonsters, GameFiles *gameFiles)
{
    auto resolve = [gameFiles](const QString &root, const QString &relativePath) {
        return gameFiles != nullptr ? gameFiles->resolve(root, relativePath) : resolvePath(root, relativePath);
    };
    QList<MonsterTrnVariant> variants;
    if (graphicsFilePath.isEmpty())
        return variants;

    // Candidate asset stems: the path without extension, and without the trailing animation letter
    QFileInfo fileInfo(graphicsFilePath);
    QString stem = QDir::cleanPath(fileInfo.absolutePath() + "/" + fileInfo.completeBaseName());
    QStringList stems = { stem };
    if (!stem.isEmpty() && QString(AnimLetters).contains(stem.back(), Qt::CaseInsensitive))
        stems.append(stem.left(stem.length() - 1));

    // Monster types using this graphics file, and the folder their asset paths are relative to
    QString assetRoot;
    QHash<QString, QString> monsterBaseTrns; // monster id -> resolved base TRN path
    for (const GameData::Monster &monster : monsters) {
        QString sprite = normalizeAssetPath(monster.sprite);
        if (sprite.isEmpty())
            continue;

        QString matchedStem;
        for (const QString &candidate : stems) {
            if (candidate.endsWith("/" + sprite, Qt::CaseInsensitive)) {
                matchedStem = candidate;
                break;
            }
        }
        if (matchedStem.isEmpty())
            continue;

        QString root = matchedStem.left(matchedStem.length() - sprite.length() - 1);
        if (assetRoot.isEmpty())
            assetRoot = root;

        QString trnPath;
        if (!monster.trn.isEmpty()) {
            trnPath = resolve(root, normalizeAssetPath(monster.trn));
            if (trnPath.isEmpty())
                continue;
        }

        monsterBaseTrns.insert(monster.id, trnPath);
        variants.append({ monster.name, trnPath, QString() });
    }

    if (variants.isEmpty())
        return variants;

    for (const GameData::UniqueMonster &unique : uniqueMonsters) {
        auto base = monsterBaseTrns.constFind(unique.type);
        if (base == monsterBaseTrns.constEnd())
            continue;

        QString uniqueTrnPath;
        if (!unique.trn.isEmpty()) {
            uniqueTrnPath = resolve(assetRoot, normalizeAssetPath(unique.trn));
            if (uniqueTrnPath.isEmpty())
                continue;
        }

        variants.append({ unique.name + " (unique)", base.value(), uniqueTrnPath });
    }

    return variants;
}
