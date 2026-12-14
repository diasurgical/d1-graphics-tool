#include "gamedata.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

#include "mpq/gamefiles.h"
#include "palette/monstertrnvariants.h"

namespace {

class JsonError {
public:
    QString message;
};

[[noreturn]] void fail(const QString &location, const QString &message)
{
    throw JsonError { location + " " + message };
}

QJsonArray arrayValue(const QJsonObject &object, const QString &key, const QString &location, bool required = true)
{
    const QJsonValue value = object.value(key);
    if (value.isUndefined() && !required) {
        return QJsonArray();
    }
    if (!value.isArray()) {
        fail(location + "." + key, "must be an array.");
    }
    return value.toArray();
}

QJsonObject objectAt(const QJsonArray &array, int index, const QString &location)
{
    if (!array[index].isObject()) {
        fail(QString("%1[%2]").arg(location).arg(index), "must be an object.");
    }
    return array[index].toObject();
}

QString stringValue(const QJsonObject &object, const QString &key, const QString &location, bool required = true)
{
    const QJsonValue value = object.value(key);
    if (value.isUndefined() && !required) {
        return QString();
    }
    if (!value.isString()) {
        fail(location + "." + key, "must be a string.");
    }
    return value.toString();
}

QStringList stringList(const QJsonObject &object, const QString &key, const QString &location, bool required = true)
{
    QStringList result;
    const QJsonArray array = arrayValue(object, key, location, required);
    for (int i = 0; i < array.count(); i++) {
        if (!array[i].isString()) {
            fail(QString("%1.%2[%3]").arg(location, key).arg(i), "must be a string.");
        }
        result.append(array[i].toString());
    }
    return result;
}

int intValue(const QJsonValue &value, const QString &location, int min, int max)
{
    const double number = value.toDouble(-1);
    if (!value.isDouble() || number != static_cast<int>(number) || number < min || number > max) {
        fail(location, QString("must be a whole number from %1 to %2.").arg(min).arg(max));
    }
    return static_cast<int>(number);
}

// The regular expression of a pattern of files, matched against the whole of a relative path
QRegularExpression patternExpression(const QString &pattern)
{
    QString expression;
    for (int i = 0; i < pattern.length(); i++) {
        const QChar c = pattern[i];
        if (c == '*' && i + 1 < pattern.length() && pattern[i + 1] == '*') {
            expression += ".*";
            i++;
        } else if (c == '*') {
            expression += "[^/]*";
        } else if (c == '?') {
            expression += "[^/]";
        } else {
            expression += QRegularExpression::escape(QString(c));
        }
    }
    return QRegularExpression(QRegularExpression::anchoredPattern(expression), QRegularExpression::CaseInsensitiveOption);
}

QStringList resolveAll(const QString &root, const QStringList &paths, GameFiles *gameFiles)
{
    QStringList result;
    for (const QString &path : paths) {
        const QString resolved = gameFiles != nullptr ? gameFiles->resolve(root, path) : resolvePath(root, path);
        if (!resolved.isEmpty()) {
            result.append(resolved);
        }
    }
    return result;
}

} // namespace

QString GameData::filePath(const QString &nameOrPath)
{
    const QString name = nameOrPath.trimmed();
    if (name.isEmpty()) {
        return QString(":/gamedata/%1.json").arg(DEFAULT);
    }
    for (const char *builtIn : { DIABLO, HELLFIRE }) {
        if (name.compare(builtIn, Qt::CaseInsensitive) == 0) {
            return QString(":/gamedata/%1.json").arg(builtIn);
        }
    }
    return name;
}

bool GameData::load(const QString &nameOrPath, QString &error)
{
    const QString path = GameData::filePath(nameOrPath);
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = QString("Failed to open the game data %1: %2").arg(path, file.errorString());
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (document.isNull()) {
        error = QString("Failed to read the game data %1: %2 at offset %3").arg(path, parseError.errorString()).arg(parseError.offset);
        return false;
    }
    if (!document.isObject()) {
        error = QString("The game data %1 must hold a JSON object.").arg(path);
        return false;
    }

    GameData data;
    try {
        const QJsonObject root = document.object();
        data.name = stringValue(root, "name", "", false);
        if (data.name.isEmpty()) {
            data.name = QFileInfo(path).completeBaseName();
        }

        const QJsonArray palettes = arrayValue(root, "palettes", "", false);
        for (int i = 0; i < palettes.count(); i++) {
            const QString location = QString("palettes[%1]").arg(i);
            const QJsonObject entry = objectAt(palettes, i, "palettes");
            data.fileMappings.append({
                stringList(entry, "files", location),
                stringList(entry, "palettes", location, false),
                stringList(entry, "translations", location, false),
            });
        }

        const QJsonArray monsters = arrayValue(root, "monsters", "", false);
        for (int i = 0; i < monsters.count(); i++) {
            const QString location = QString("monsters[%1]").arg(i);
            const QJsonObject entry = objectAt(monsters, i, "monsters");
            data.monsters.append({
                stringValue(entry, "id", location),
                stringValue(entry, "name", location),
                stringValue(entry, "sprite", location),
                stringValue(entry, "trn", location, false),
            });
        }

        const QJsonArray uniqueMonsters = arrayValue(root, "uniqueMonsters", "", false);
        for (int i = 0; i < uniqueMonsters.count(); i++) {
            const QString location = QString("uniqueMonsters[%1]").arg(i);
            const QJsonObject entry = objectAt(uniqueMonsters, i, "uniqueMonsters");
            const UniqueMonster unique = {
                stringValue(entry, "type", location),
                stringValue(entry, "name", location),
                stringValue(entry, "trn", location, false),
            };
            if (data.findMonster(unique.type) == nullptr) {
                fail(location + ".type", QString("refers to the unknown monster %1.").arg(unique.type));
            }
            data.uniqueMonsters.append(unique);
        }

        const QJsonArray specials = arrayValue(root, "specials", "", false);
        for (int i = 0; i < specials.count(); i++) {
            const QString location = QString("specials[%1]").arg(i);
            const QJsonObject entry = objectAt(specials, i, "specials");
            Specials tilesetSpecials;
            tilesetSpecials.files = stringList(entry, "files", location);
            const QJsonArray frames = arrayValue(entry, "frames", location);
            for (int j = 0; j < frames.count(); j++) {
                const QString frameLocation = QString("%1.frames[%2]").arg(location).arg(j);
                const QJsonArray values = frames[j].toArray();
                if (values.count() != 2 && values.count() != 4) {
                    fail(frameLocation, "must be [subtile, frame] or [subtile, frame, dx, dy].");
                }
                // numbered from 1, like the map of --specials-map and the GUI
                D1Specials::Entry special;
                special.subtile = static_cast<quint16>(intValue(values[0], frameLocation + "[0]", 1, 0xFFFF) - 1);
                special.frame = intValue(values[1], frameLocation + "[1]", 1, 0xFFFF) - 1;
                if (values.count() == 4) {
                    special.dx = intValue(values[2], frameLocation + "[2]", -0xFFFF, 0xFFFF);
                    special.dy = intValue(values[3], frameLocation + "[3]", -0xFFFF, 0xFFFF);
                }
                tilesetSpecials.entries.append(special);
            }
            data.specials.append(tilesetSpecials);
        }

        const QJsonValue tiledValue = root.value("tiled");
        if (!tiledValue.isUndefined() && !tiledValue.isObject()) {
            fail("tiled", "must be an object.");
        }
        const QJsonObject tiled = tiledValue.toObject();
        const QJsonArray tiledMonsters = arrayValue(tiled, "monsters", "tiled", false);
        for (int i = 0; i < tiledMonsters.count(); i++) {
            const QString location = QString("tiled.monsters[%1]").arg(i);
            const QJsonObject entry = objectAt(tiledMonsters, i, "tiled.monsters");
            const TiledMonster tile = {
                stringValue(entry, "name", location),
                stringValue(entry, "monster", location),
            };
            if (data.findMonster(tile.monster) == nullptr) {
                fail(location + ".monster", QString("refers to the unknown monster %1.").arg(tile.monster));
            }
            data.tiledMonsters.append(tile);
        }
        const QJsonArray tiledObjects = arrayValue(tiled, "objects", "tiled", false);
        for (int i = 0; i < tiledObjects.count(); i++) {
            const QString location = QString("tiled.objects[%1]").arg(i);
            // null for a tile the DUN extension does not use
            if (tiledObjects[i].isNull()) {
                data.tiledObjects.append(TiledObject());
                continue;
            }
            const QJsonObject entry = objectAt(tiledObjects, i, "tiled.objects");
            TiledObject tile;
            tile.name = stringValue(entry, "name", location);
            tile.sprite = stringValue(entry, "sprite", location, false);
            if (entry.contains("frame")) {
                tile.frame = intValue(entry.value("frame"), location + ".frame", 1, 0xFFFF);
            }
            data.tiledObjects.append(tile);
        }
    } catch (const JsonError &e) {
        error = QString("Invalid game data %1: %2").arg(path, e.message.trimmed());
        return false;
    }

    *this = data;
    return true;
}

QStringList GameData::findRoots(const QString &filePath, const QStringList &patterns)
{
    QStringList roots;
    const QString path = QDir::fromNativeSeparators(QFileInfo(filePath).absoluteFilePath());
    QList<QRegularExpression> expressions;
    for (const QString &pattern : patterns) {
        expressions.append(patternExpression(QDir::fromNativeSeparators(pattern)));
    }

    // from the shortest relative path to the longest
    for (int pos = path.lastIndexOf('/'); pos >= 0; pos = pos == 0 ? -1 : path.lastIndexOf('/', pos - 1)) {
        const QString relativePath = path.mid(pos + 1);
        for (const QRegularExpression &expression : expressions) {
            if (expression.match(relativePath).hasMatch()) {
                roots.append(pos == 0 ? QString("/") : path.left(pos));
                break;
            }
        }
    }
    return roots;
}

GameData::FileAssets GameData::assetsFor(const QString &filePath, GameFiles *gameFiles) const
{
    for (const FileMapping &mapping : this->fileMappings) {
        for (const QString &root : GameData::findRoots(filePath, mapping.files)) {
            FileAssets assets = { resolveAll(root, mapping.palettes, gameFiles), resolveAll(root, mapping.translations, gameFiles) };
            if (!assets.palettes.isEmpty() || !assets.translations.isEmpty()) {
                return assets;
            }
        }
    }
    return FileAssets();
}

bool GameData::specialsFor(const QString &celFilePath, D1Specials &result) const
{
    for (const Specials &tilesetSpecials : this->specials) {
        if (!GameData::findRoots(celFilePath, tilesetSpecials.files).isEmpty()) {
            result = D1Specials(tilesetSpecials.entries);
            return true;
        }
    }
    return false;
}

const GameData::Monster *GameData::findMonster(const QString &id) const
{
    for (const Monster &monster : this->monsters) {
        if (monster.id == id) {
            return &monster;
        }
    }
    return nullptr;
}
