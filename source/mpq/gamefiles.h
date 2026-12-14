#pragma once

#include <memory>
#include <vector>

#include <QList>
#include <QString>
#include <QStringList>

class MpqArchive;

/**
 * The files of the game as the game sees them, looked up across several sources: MPQs or folders (an extracted MPQ or
 * the folder of a mod). The first source that holds a file wins, like the game reads a mod over hellfire.mpq over
 * DIABDAT.MPQ. Paths are relative to the root of the sources (e.g. levels/l1data/l1.pal) and are matched
 * case-insensitively.
 *
 * The MPQs are opened once and kept open, also the ones opened to browse them, and their files are extracted to their
 * extract folder on demand.
 */
class GameFiles {
public:
    GameFiles();
    ~GameFiles();
    GameFiles(const GameFiles &) = delete;
    GameFiles &operator=(const GameFiles &) = delete;

    // Open the MPQ at path, or return it if it is open already. Returns null and sets error on failure.
    MpqArchive *openArchive(const QString &path, QString &error);
    // The open archive that the file at path is extracted from, null if none
    const MpqArchive *archiveOfPath(const QString &path) const;

    /**
     * Set the sources, highest priority first, each an MPQ or a folder. Sources that do not exist or can not be opened
     * are left out, the returned messages tell why (each source only once).
     */
    QStringList setSources(const QStringList &sources);
    bool hasSources() const;
    /**
     * Where the game loads a source in the order: 0 for the base game (DIABDAT.MPQ, spawn.mpq), 1 for Hellfire
     * (hellfire.mpq and the hf*.mpq), 2 for the rest (mods, languages), which are loaded over the ones before.
     */
    static int loadOrder(const QString &path);

    // The files of all sources (relative paths), each once, sorted naturally
    QStringList files() const;

    // The path of the file in the first source that holds it (extracted if it is in an MPQ), empty if none does
    QString find(const QString &relativePath);
    /**
     * Find a file for opening it: from an MPQ, the files of its folder (e.g. the MIN/TIL/SOL/AMP of a tileset) are
     * extracted with it. Returns an empty string and sets error if none of the sources holds the file.
     */
    QString findForOpening(const QString &relativePath, QString &error);
    /**
     * The path of relativePath under root, a folder whose files are in the game paths (e.g. the folder of a mod that is
     * not one of the sources): the one in root, or else the one of the sources. If root is the root of a source, the
     * file is looked up in the sources only, in their order.
     */
    QString resolve(const QString &root, const QString &relativePath);
    // The files with the suffix (e.g. pal) directly in folder (e.g. levels/l1data), of all sources, the one of the
    // first source for each name
    QStringList list(const QString &folder, const QString &suffix);
    // The path of a file relative to the root of the source it is in, empty if it is in none of them
    QString relativePath(const QString &path) const;

private:
    struct Source {
        // the folder, or the extract folder of the archive
        QString root;
        // null for a folder
        MpqArchive *archive;
    };

    std::vector<std::unique_ptr<MpqArchive>> archives;
    QList<Source> sources;
    // the sources that failed, so they are reported once
    QStringList reported;
};
