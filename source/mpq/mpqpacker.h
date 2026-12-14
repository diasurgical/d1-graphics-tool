#pragma once

#include <functional>

#include <QString>
#include <QStringList>

// Packs a folder into an MPQ, for distributing a mod
namespace MpqPacker {

enum class Profile {
    DevilutionX, // the smallest archive DevilutionX reads on every platform
    Compatible,  // no compression, readable by any MPQ reader
};

// The names of the profiles, as stored in the config and given on the command line
constexpr const char *DEVILUTIONX = "devilutionx";
constexpr const char *COMPATIBLE = "compatible";

// The profile of a name, DevilutionX for unknown names
Profile profileFromName(const QString &name);

struct Report {
    bool usedListfile = false;
    int packed = 0;
    qint64 inputSize = 0;
    qint64 outputSize = 0;
    // entries of the listfile that are not in the folder
    QStringList missing;
    // files whose path can not be a name in an archive, with the reason
    QStringList rejected;
    // files left out because another file in the folder has the same name apart from upper/lower case (possible on
    // case-sensitive file systems), which an archive can not hold both of
    QStringList collisions;
};

// Called before each file is packed, returns false to cancel
using Progress = std::function<bool(int done, int total, const QString &file)>;

// The archive a folder is packed into: the folder name with .mpq, next to the folder
QString defaultOutput(const QString &folder);

// The outcome of packing, and how many files were left out
QString summary(const QString &output, const Report &report);

// The files that were left out, one line each
QStringList details(const Report &report);

// Packs the files of |folder| into |output|. A (listfile) in the folder selects the files to pack, otherwise every
// file under the folder is packed. The archive gets a (listfile) of the packed files. The output is only replaced
// once the archive is complete, returns false on errors and when canceled (with an empty error).
bool pack(const QString &folder, const QString &output, Profile profile, const Progress &progress, Report &report, QString &error);

} // namespace MpqPacker
