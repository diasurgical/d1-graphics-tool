#pragma once

#include <QList>
#include <QString>
#include <QStringList>

#include "d1formats/d1specials.h"

class GameFiles;

/**
 * The tables about the files of a game that mods might change: which palettes and translations a graphics file is
 * shown with, the monster types and unique monsters with their translations, the special frames of the tilesets and
 * the tiles of the Tiled tilesets.
 *
 * They are read from a JSON file, the ones of retail Diablo and Hellfire are built in. All paths are relative to the
 * folder of the extracted MPQ (e.g. levels/l1data/l1.pal) and are matched case-insensitively. The patterns of "files"
 * are matched against the end of the path of a file: * matches any characters except /, ** also matches /, and
 * ? matches a single character. The folder before the matched part is the one the other paths are relative to.
 */
class GameData {
public:
    // names of the built-in game data, for Config "GameData" and --game-data
    static constexpr const char *DIABLO = "diablo";
    static constexpr const char *HELLFIRE = "hellfire";
    static constexpr const char *DEFAULT = HELLFIRE;

    struct FileMapping {
        QStringList files;
        // palettes to show the files with, the first one is selected
        QStringList palettes;
        // translations the game applies when drawing the files (e.g. stone curse, infravision)
        QStringList translations;
    };

    struct Monster {
        // e.g. MT_NZOMBIE, used by the unique monsters and the Tiled tiles to refer to the monster
        QString id;
        QString name;
        // the graphics without the animation letter and the extension (e.g. monsters/zombie/zombie)
        QString sprite;
        // the translation applied to the graphics when they are loaded, empty for none
        QString trn;
    };

    struct UniqueMonster {
        // id of the monster type
        QString type;
        QString name;
        // the translation applied on top of the one of the monster type, empty for none
        QString trn;
    };

    struct Specials {
        QStringList files;
        QList<D1Specials::Entry> entries;
    };

    struct TiledMonster {
        QString name;
        // id of the monster
        QString monster;
    };

    struct TiledObject {
        // empty for the tiles the DUN extension does not use
        QString name;
        // empty for a tile without graphics
        QString sprite;
        // frame shown when the object is placed in the game, numbered from 1
        int frame = 1;
    };

    // The palettes and translations of a file, resolved to existing files
    struct FileAssets {
        QStringList palettes;
        QStringList translations;
    };

    QString name;
    QList<FileMapping> fileMappings;
    QList<Monster> monsters;
    QList<UniqueMonster> uniqueMonsters;
    QList<Specials> specials;
    // the tiles of the monster and object tilesets of the Tiled setup in tiled/, in the order of
    // the tilesets
    QList<TiledMonster> tiledMonsters;
    QList<TiledObject> tiledObjects;

    // The JSON file of the game data: a built-in name (diablo or hellfire) or the path of a JSON file
    static QString filePath(const QString &nameOrPath);
    // Load the game data of a built-in name or a JSON file. Returns false and sets error on failure.
    bool load(const QString &nameOrPath, QString &error);

    // The folders under which relativePath matches the end of filePath by a pattern of files, closest first
    static QStringList findRoots(const QString &filePath, const QStringList &patterns);

    // The palettes and translations of the first file mapping that matches filePath and whose files exist. The files
    // are looked up next to filePath, and else in gameFiles if given (see GameFiles::resolve).
    FileAssets assetsFor(const QString &filePath, GameFiles *gameFiles = nullptr) const;
    // The special frames the game draws on a tileset. Returns false if there are none.
    bool specialsFor(const QString &celFilePath, D1Specials &result) const;
    const Monster *findMonster(const QString &id) const;
};
