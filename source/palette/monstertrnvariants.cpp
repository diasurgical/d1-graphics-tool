#include "monstertrnvariants.h"

#include <algorithm>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QTextStream>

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

/** Resolve relativePath under baseDir, matching each path component case-insensitively. */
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

QString normalizeAssetPath(const QString &path)
{
    QString result = path.trimmed();
    result.replace('\\', '/');
    return result;
}

} // namespace

QList<MonsterTrnVariant> findMonsterTrnVariants(const QString &graphicsFilePath, const QString &dataFolder)
{
    QList<MonsterTrnVariant> variants;
    if (dataFolder.isEmpty() || graphicsFilePath.isEmpty())
        return variants;

    QString monstDatPath = findTsv(dataFolder, "monstdat.tsv");
    if (monstDatPath.isEmpty())
        return variants;

    // Candidate asset stems: the path without extension, and without the trailing animation letter
    QFileInfo fileInfo(graphicsFilePath);
    QString stem = QDir::cleanPath(fileInfo.absolutePath() + "/" + fileInfo.completeBaseName());
    QStringList stems = { stem };
    if (!stem.isEmpty() && QString(AnimLetters).contains(stem.back(), Qt::CaseInsensitive))
        stems.append(stem.left(stem.length() - 1));

    // Monster types using this graphics file, and the folder their asset paths are relative to
    QString assetRoot;
    QHash<QString, QString> monsterBaseTrns; // _monster_id -> resolved base TRN path
    for (const TsvRow &row : readTsv(monstDatPath)) {
        QString suffix = normalizeAssetPath(row.value("assetsSuffix"));
        if (suffix.isEmpty())
            continue;

        QString matchedStem;
        for (const QString &candidate : stems) {
            if (candidate.endsWith("/" + suffix, Qt::CaseInsensitive)) {
                matchedStem = candidate;
                break;
            }
        }
        if (matchedStem.isEmpty())
            continue;

        QString root = matchedStem.left(matchedStem.length() - suffix.length() - 1);
        if (assetRoot.isEmpty())
            assetRoot = root;

        QString trnFile = normalizeAssetPath(row.value("trnFile"));
        QString trnPath;
        if (!trnFile.isEmpty()) {
            trnPath = resolvePath(root, trnFile + ".trn");
            if (trnPath.isEmpty())
                continue;
        }

        QString monsterId = row.value("_monster_id");
        monsterBaseTrns.insert(monsterId, trnPath);
        variants.append({ row.value("name"), trnPath, QString() });
    }

    if (variants.isEmpty())
        return variants;

    QString uniqueMonstDatPath = findTsv(dataFolder, "unique_monstdat.tsv");
    if (uniqueMonstDatPath.isEmpty())
        return variants;

    for (const TsvRow &row : readTsv(uniqueMonstDatPath)) {
        auto base = monsterBaseTrns.constFind(row.value("type"));
        if (base == monsterBaseTrns.constEnd())
            continue;

        QString trn = normalizeAssetPath(row.value("trn"));
        QString uniqueTrnPath;
        if (!trn.isEmpty()) {
            uniqueTrnPath = resolvePath(assetRoot, "monsters/" + trn + ".trn");
            if (uniqueTrnPath.isEmpty())
                continue;
        }

        variants.append({ row.value("name") + " (unique)", base.value(), uniqueTrnPath });
    }

    return variants;
}
