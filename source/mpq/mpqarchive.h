#pragma once

#include <QHash>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>

struct mpqfs_archive;

/**
 * A read-only MPQ archive (DIABDAT.MPQ, hellfire.mpq, spawn.mpq, ...) whose files are extracted to a temporary folder
 * on demand, so they can be opened by path like the files of an extracted MPQ. The temporary folder is removed when the
 * archive is destroyed.
 *
 * MPQs can not list their files, so the files are the ones of the built-in listfiles of the retail archives and of the
 * (listfile) of the archive itself (as mods usually have one) that the archive holds. All paths use / separators and are
 * relative to the root of the archive (e.g. levels/l1data/l1.cel), like the paths of the game data.
 */
class MpqArchive {
public:
    MpqArchive() = default;
    ~MpqArchive();
    MpqArchive(const MpqArchive &) = delete;
    MpqArchive &operator=(const MpqArchive &) = delete;

    // Whether path is named like an MPQ archive
    static bool isMpqPath(const QString &path);

    // Open the archive. Returns false and sets error on failure.
    bool open(const QString &path, QString &error);

    QString filePath() const
    {
        return this->path;
    }
    // The files of the archive, sorted case-insensitively
    const QStringList &files() const
    {
        return this->fileList;
    }
    // The folder the files are extracted to
    QString extractFolder() const
    {
        return this->tempDir.path();
    }
    // Whether path is a file extracted from this archive
    bool isExtractedPath(const QString &path) const;
    // Whether the archive holds the file (case-insensitively, like the game)
    bool hasFile(const QString &file) const;
    // Read a file of the archive. Returns false and sets error on failure.
    bool readFile(const QString &file, QByteArray &data, QString &error) const;
    /**
     * Extract a single file (if not extracted yet). Returns the path of the extracted file, or an empty string if the
     * archive does not hold it, or if it can not be extracted, then error is set.
     */
    QString extractFile(const QString &file, QString &error);

    /**
     * Extract the files (if not extracted yet) to the extract folder. The files that can not be read from the archive
     * are skipped and their errors added to readErrors. Returns false and sets error if a file can not be written.
     */
    bool extract(const QStringList &files, QStringList &readErrors, QString &error);

    /**
     * Extract a file for opening it: the files of its folder (e.g. the MIN/TIL/SOL/AMP of a tileset and the palettes
     * next to it) and the palettes and translations of the archive (which the game data and the monster data refer to).
     * Returns the path of the extracted file, or an empty string and sets error on failure.
     */
    QString extractForOpening(const QString &file, QString &error);

private:
    QString localPath(const QString &file) const;
    // The spelling of file in the listfiles, or file itself if it is not listed
    QString spelling(const QString &file) const;

    QString path;
    mpqfs_archive *archive = nullptr;
    QStringList fileList;
    // the lowercase paths of fileList and their spelling
    QHash<QString, QString> spellings;
    QTemporaryDir tempDir;
    // the lowercase paths of the files that are extracted, and where they are extracted to
    QHash<QString, QString> extracted;
};
