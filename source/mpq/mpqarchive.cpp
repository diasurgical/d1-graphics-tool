#include "mpqarchive.h"

#include <QCollator>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>

#include <algorithm>
#include <cstdlib>

#include <mpqfs/mpqfs.h>

namespace {

// the listfiles of the retail archives (from diasurgical/devilutionx-asset-optimizer)
constexpr const char *BUILT_IN_LISTFILES[] = {
    ":/listfiles/diabdat-listfile.txt",
    ":/listfiles/hellfire-listfile.txt",
    ":/listfiles/hfmonk-listfile.txt",
    ":/listfiles/hfmusic-listfile.txt",
    ":/listfiles/hfvoice-listfile.txt",
    ":/listfiles/spawn-listfile.txt",
};

QString errorMessage(mpqfs_error_code code)
{
    return QString::fromUtf8(mpqfs_error_message(code));
}

// The name of a file in the archive, which uses \ separators
QByteArray archiveName(const QString &file)
{
    return QString(file).replace('/', '\\').toUtf8();
}

// The entry of a listfile as a path with / separators, or an empty string if it is not a plain relative path (it is
// used as a path in the extract folder, so it must not lead out of it)
QString normalizeEntry(QString entry)
{
    entry = entry.trimmed().replace('\\', '/');
    const QStringList parts = entry.split('/');
    for (const QString &part : parts) {
        if (part.isEmpty() || part == "." || part == ".." || part.contains(':')) {
            return QString();
        }
    }
    return entry;
}

void appendEntries(const QByteArray &listfile, QStringList &entries)
{
    // a listfile separates the entries by line breaks or semicolons
    for (const QByteArray &line : listfile.split('\n')) {
        for (const QByteArray &entry : line.split(';')) {
            entries.append(QString::fromUtf8(entry));
        }
    }
}

} // namespace

MpqArchive::~MpqArchive()
{
    mpqfs_close(this->archive);
}

bool MpqArchive::isMpqPath(const QString &path)
{
    return QFileInfo(path).suffix().compare("mpq", Qt::CaseInsensitive) == 0;
}

bool MpqArchive::open(const QString &path, QString &error)
{
    if (this->archive != nullptr) {
        error = "The archive is already open.";
        return false;
    }
    if (!this->tempDir.isValid()) {
        error = "Failed to create a temporary folder: " + this->tempDir.errorString();
        return false;
    }

#ifdef Q_OS_WIN
    // mpqfs takes UTF-8 paths on Windows
    const QByteArray nativePath = QDir::toNativeSeparators(path).toUtf8();
#else
    const QByteArray nativePath = QFile::encodeName(path);
#endif
    const mpqfs_error_code result = mpqfs_open(nativePath.constData(), &this->archive);
    if (result != MPQFS_OK) {
        error = QString("Failed to open %1: %2").arg(QDir::toNativeSeparators(path), errorMessage(result));
        return false;
    }
    this->path = path;

    QStringList entries;
    for (const char *listfile : BUILT_IN_LISTFILES) {
        QFile file(listfile);
        if (file.open(QIODevice::ReadOnly)) {
            appendEntries(file.readAll(), entries);
        }
    }
    void *ownListfile = nullptr;
    size_t size = 0;
    if (mpqfs_read_file(this->archive, "(listfile)", &ownListfile, &size) == MPQFS_OK) {
        appendEntries(QByteArray(static_cast<const char *>(ownListfile), static_cast<int>(size)), entries);
        free(ownListfile);
    }

    // the names of the files are case-insensitive in an MPQ, the first spelling is kept
    QSet<QString> seen;
    for (const QString &entry : entries) {
        const QString file = normalizeEntry(entry);
        if (file.isEmpty() || seen.contains(file.toLower())) {
            continue;
        }
        seen.insert(file.toLower());
        if (mpqfs_has_file(this->archive, archiveName(file).constData())) {
            this->fileList.append(file);
        }
    }
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(this->fileList.begin(), this->fileList.end(), [&collator](const QString &a, const QString &b) { return collator.compare(a, b) < 0; });
    return true;
}

QString MpqArchive::localPath(const QString &file) const
{
    return this->tempDir.path() + "/" + file;
}

bool MpqArchive::isExtractedPath(const QString &path) const
{
    if (path.isEmpty() || this->archive == nullptr) {
        return false;
    }
    const QString root = QDir::cleanPath(QFileInfo(this->tempDir.path()).absoluteFilePath()) + "/";
    return QDir::cleanPath(QFileInfo(path).absoluteFilePath()).startsWith(root);
}

bool MpqArchive::extract(const QStringList &files, QStringList &readErrors, QString &error)
{
    for (const QString &file : files) {
        if (this->extracted.contains(file.toLower())) {
            continue;
        }
        const QByteArray name = archiveName(file);
        if (!mpqfs_has_file(this->archive, name.constData())) {
            readErrors.append(QString("Failed to read %1 from %2: not in the archive.").arg(QDir::toNativeSeparators(file), QFileInfo(this->path).fileName()));
            continue;
        }
        const QString target = this->localPath(file);
        if (!QDir().mkpath(QFileInfo(target).absolutePath())) {
            error = QString("Failed to create the folder of %1.").arg(QDir::toNativeSeparators(target));
            return false;
        }
        size_t size = 0;
        void *data = nullptr;
        mpqfs_error_code result = mpqfs_file_size(this->archive, name.constData(), &size);
        if (result == MPQFS_OK && size != 0) {
            result = mpqfs_read_file(this->archive, name.constData(), &data, &size);
        }
        if (result != MPQFS_OK) {
            readErrors.append(QString("Failed to read %1 from %2: %3").arg(QDir::toNativeSeparators(file), QFileInfo(this->path).fileName(), errorMessage(result)));
            continue;
        }
        QFile output(target);
        const bool written = output.open(QIODevice::WriteOnly) && output.write(static_cast<const char *>(data), static_cast<qint64>(size)) == static_cast<qint64>(size);
        free(data);
        if (!written) {
            error = QString("Failed to write %1: %2").arg(QDir::toNativeSeparators(target), output.errorString());
            return false;
        }
        this->extracted.insert(file.toLower());
    }
    return true;
}

QString MpqArchive::extractForOpening(const QString &file, QString &error)
{
    QStringList readErrors;
    if (!this->extract({ file }, readErrors, error)) {
        return QString();
    }
    if (!readErrors.isEmpty()) {
        error = readErrors.first();
        return QString();
    }

    // the other files are optional
    const QString folder = file.contains('/') ? file.left(file.lastIndexOf('/') + 1) : QString();
    QStringList files;
    for (const QString &entry : this->fileList) {
        const QString suffix = QFileInfo(entry).suffix().toLower();
        const bool inFolder = entry.startsWith(folder, Qt::CaseInsensitive) && entry.indexOf('/', folder.length()) < 0;
        if (inFolder || suffix == "pal" || suffix == "trn") {
            files.append(entry);
        }
    }
    if (!this->extract(files, readErrors, error)) {
        return QString();
    }
    return this->localPath(file);
}
