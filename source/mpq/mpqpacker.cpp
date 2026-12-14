#include "mpqpacker.h"

#include <algorithm>

#include <QCollator>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSet>

#include <mpqfs/mpqfs.h>

namespace MpqPacker {

namespace {

constexpr const char *LISTFILE = "(listfile)";
// the longest name Storm accepts (MAX_PATH without the terminator)
constexpr int MAX_NAME_LENGTH = 259;

QString errorMessage(mpqfs_error_code code)
{
    return QString::fromUtf8(mpqfs_error_message(code));
}

QByteArray nativePath(const QString &path)
{
#ifdef Q_OS_WIN
    // mpqfs takes UTF-8 paths on Windows
    return QDir::toNativeSeparators(path).toUtf8();
#else
    return QFile::encodeName(path);
#endif
}

// Why a path (with / separators) can not be the name of a file in an archive, or an empty string if it can
QString invalidReason(const QString &file)
{
    for (const QString &part : file.split('/')) {
        if (part.isEmpty() || part == "." || part == "..") {
            return "not a path inside the folder";
        }
    }
    for (const QChar c : file) {
        // the game looks files up by ASCII names, and \ separates the folders of a name
        if (c.unicode() < 0x20 || c.unicode() > 0x7E) {
            return "only ASCII characters can be used in names";
        }
        if (c == '\\') {
            return "\\ separates folders in an archive";
        }
    }
    if (file.length() > MAX_NAME_LENGTH) {
        return QString("longer than %1 characters").arg(MAX_NAME_LENGTH);
    }
    return QString();
}

QByteArray archiveName(const QString &file)
{
    return QString(file).replace('/', '\\').toLatin1();
}

unsigned methodsOf(Profile profile)
{
    if (profile == Profile::Compatible) {
        return MPQFS_COMPRESS_NONE;
    }
    // DevilutionX reads all three, each sector gets the smallest
    return MPQFS_COMPRESS_PKWARE | MPQFS_COMPRESS_ZLIB | MPQFS_COMPRESS_BZIP2;
}

// The files under the folder (relative paths with / separators), without the listfile at its root
QStringList filesUnder(const QString &folder, QString &listfile)
{
    QStringList files;
    const QDir dir(folder);
    QDirIterator it(folder, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString file = dir.relativeFilePath(it.next());
        if (file.compare(LISTFILE, Qt::CaseInsensitive) == 0) {
            listfile = file;
            continue;
        }
        files.append(file);
    }
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(files.begin(), files.end(), [&collator](const QString &a, const QString &b) { return collator.compare(a, b) < 0; });
    return files;
}

// The entries of a listfile, which separates them by line breaks or semicolons
QStringList listfileEntries(const QByteArray &listfile)
{
    QStringList entries;
    for (const QByteArray &line : listfile.split('\n')) {
        for (const QByteArray &entry : line.split(';')) {
            const QString name = QString::fromUtf8(entry).trimmed().replace('\\', '/');
            if (!name.isEmpty() && name.compare(LISTFILE, Qt::CaseInsensitive) != 0) {
                entries.append(name);
            }
        }
    }
    return entries;
}

struct Entry {
    QString name; // in the archive, with / separators
    QString path; // relative to the folder
};

// The files to pack
bool selectFiles(const QString &folder, QList<Entry> &selected, Report &report, QString &error)
{
    QString listfile;
    const QStringList files = filesUnder(folder, listfile);

    // the files under each name, as an archive does not tell apart names that only differ in case
    QHash<QString, QStringList> byName;
    for (const QString &file : files) {
        byName[file.toLower()].append(file);
    }

    // a file is packed under the name of its first spelling (the one of the listfile), the others collide with it
    auto select = [&](const QString &name, const QStringList &spellings) {
        const QString reason = invalidReason(name);
        if (!reason.isEmpty()) {
            report.rejected.append(QString("%1: %2").arg(QDir::toNativeSeparators(name), reason));
            return;
        }
        const QString file = spellings.contains(name) ? name : spellings.first();
        selected.append({ name, file });
        for (const QString &other : spellings) {
            if (other != file) {
                report.collisions.append(QString("%1 (an MPQ can not hold it next to %2)").arg(QDir::toNativeSeparators(other), QDir::toNativeSeparators(file)));
            }
        }
    };

    if (listfile.isEmpty()) {
        QSet<QString> seen;
        for (const QString &file : files) {
            const QString key = file.toLower();
            if (!seen.contains(key)) {
                seen.insert(key);
                select(file, byName[key]);
            }
        }
        return true;
    }

    report.usedListfile = true;
    QFile file(folder + "/" + listfile);
    if (!file.open(QIODevice::ReadOnly)) {
        error = QString("Failed to read %1: %2").arg(QDir::toNativeSeparators(file.fileName()), file.errorString());
        return false;
    }
    QSet<QString> seen;
    for (const QString &entry : listfileEntries(file.readAll())) {
        const QString key = entry.toLower();
        if (seen.contains(key)) {
            continue;
        }
        seen.insert(key);
        const auto it = byName.constFind(key);
        if (it == byName.constEnd()) {
            report.missing.append(QDir::toNativeSeparators(entry));
            continue;
        }
        // the name in the archive is the one of the listfile
        select(entry, it.value());
    }
    return true;
}

} // namespace

Profile profileFromName(const QString &name)
{
    return name.compare(COMPATIBLE, Qt::CaseInsensitive) == 0 ? Profile::Compatible : Profile::DevilutionX;
}

QString summary(const QString &output, const Report &report)
{
    auto size = [](qint64 bytes) {
        return bytes < 1024 * 1024 ? QString("%1 KB").arg((bytes + 1023) / 1024) : QString("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
    };
    QString text = QString("Packed %1 file(s) (%2) into %3 (%4).")
                       .arg(report.packed)
                       .arg(size(report.inputSize), QDir::toNativeSeparators(output), size(report.outputSize));
    if (report.usedListfile) {
        text += "\nThe files were selected by the (listfile) of the folder.";
    }
    if (!report.missing.isEmpty()) {
        text += QString("\n%1 file(s) of the listfile were not found.").arg(report.missing.count());
    }
    if (!report.rejected.isEmpty()) {
        text += QString("\n%1 file(s) were left out, their path can not be used in an MPQ.").arg(report.rejected.count());
    }
    if (!report.collisions.isEmpty()) {
        text += QString("\n%1 file(s) were left out, as another file in the folder has the same name apart from upper/lower case.").arg(report.collisions.count());
    }
    return text;
}

QStringList details(const Report &report)
{
    QStringList lines;
    for (const QString &file : report.missing) {
        lines.append("Not found: " + file);
    }
    for (const QString &file : report.rejected) {
        lines.append("Invalid name: " + file);
    }
    for (const QString &file : report.collisions) {
        lines.append("Same name apart from case: " + file);
    }
    return lines;
}

QString defaultOutput(const QString &folder)
{
    const QFileInfo info(QDir::cleanPath(folder));
    return info.absolutePath() + "/" + info.fileName() + ".mpq";
}

bool pack(const QString &folderPath, const QString &output, Profile profile, const Progress &progress, Report &report, QString &error)
{
    // the files are found relative to the absolute path
    const QString folder = QFileInfo(folderPath).absoluteFilePath();
    report = Report();
    error.clear();

    if (!QFileInfo(folder).isDir()) {
        error = QString("%1 is not a folder.").arg(QDir::toNativeSeparators(folder));
        return false;
    }
    QList<Entry> files;
    if (!selectFiles(folder, files, report, error)) {
        return false;
    }

    // the archive is written next to the output, and only replaces it once it is complete
    const QString partial = output + ".part";
    const unsigned methods = methodsOf(profile);
    // the hash table needs a free slot besides the files and the listfile
    const uint32_t hashTableSize = static_cast<uint32_t>(files.count()) + 2;
    // the default sector size of 4 KiB, as devilutionx.mpq: larger sectors compress better, but readers keep one per open
    // file in memory, which low-end devices may not have
    mpqfs_writer_t *writer = nullptr;
    mpqfs_error_code result = mpqfs_writer_create(nativePath(partial).constData(), hashTableSize, &writer);
    if (result != MPQFS_OK) {
        error = QString("Failed to create %1: %2").arg(QDir::toNativeSeparators(partial), errorMessage(result));
        return false;
    }
    auto abort = [&]() {
        mpqfs_writer_discard(writer);
        QFile::remove(partial);
        return false;
    };

    QByteArray listfile;
    for (int i = 0; i < files.count(); i++) {
        const QString &file = files[i].name;
        if (progress && !progress(i, files.count(), file)) {
            return abort();
        }
        QFile input(folder + "/" + files[i].path);
        if (!input.open(QIODevice::ReadOnly)) {
            error = QString("Failed to read %1: %2").arg(QDir::toNativeSeparators(input.fileName()), input.errorString());
            return abort();
        }
        const QByteArray data = input.readAll();
        const QByteArray name = archiveName(file);
        result = mpqfs_writer_add_file_ex(writer, name.constData(), data.constData(), static_cast<size_t>(data.size()), methods);
        if (result != MPQFS_OK) {
            error = QString("Failed to pack %1: %2").arg(QDir::toNativeSeparators(file), errorMessage(result));
            return abort();
        }
        listfile.append(name).append("\r\n");
        report.packed++;
        report.inputSize += data.size();
    }
    if (progress && !progress(files.count(), files.count(), QString())) {
        return abort();
    }
    result = mpqfs_writer_add_file_ex(writer, LISTFILE, listfile.constData(), static_cast<size_t>(listfile.size()), methods);
    if (result != MPQFS_OK) {
        error = QString("Failed to pack the listfile: %1").arg(errorMessage(result));
        return abort();
    }
    result = mpqfs_writer_close(writer);
    if (result != MPQFS_OK) {
        QFile::remove(partial);
        error = QString("Failed to write %1: %2").arg(QDir::toNativeSeparators(partial), errorMessage(result));
        return false;
    }

    if (QFileInfo::exists(output) && !QFile::remove(output)) {
        QFile::remove(partial);
        error = QString("Failed to replace %1.").arg(QDir::toNativeSeparators(output));
        return false;
    }
    if (!QFile::rename(partial, output)) {
        error = QString("Failed to rename %1 to %2.").arg(QDir::toNativeSeparators(partial), QDir::toNativeSeparators(output));
        return false;
    }
    report.outputSize = QFileInfo(output).size();
    return true;
}

} // namespace MpqPacker
