#include "gamefiles.h"

#include <algorithm>

#include <QCollator>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QSet>

#include "mpq/mpqarchive.h"
#include "palette/monstertrnvariants.h"

namespace {

QString cleanAbsolutePath(const QString &path)
{
    return QDir::cleanPath(QFileInfo(path).absoluteFilePath());
}

} // namespace

GameFiles::GameFiles() = default;

GameFiles::~GameFiles() = default;

MpqArchive *GameFiles::openArchive(const QString &path, QString &error)
{
    const QFileInfo info(path);
    for (const std::unique_ptr<MpqArchive> &archive : this->archives) {
        if (QFileInfo(archive->filePath()) == info) {
            return archive.get();
        }
    }
    auto archive = std::make_unique<MpqArchive>();
    if (!archive->open(path, error)) {
        return nullptr;
    }
    this->archives.push_back(std::move(archive));
    return this->archives.back().get();
}

const MpqArchive *GameFiles::archiveOfPath(const QString &path) const
{
    for (const std::unique_ptr<MpqArchive> &archive : this->archives) {
        if (archive->isExtractedPath(path)) {
            return archive.get();
        }
    }
    return nullptr;
}

QStringList GameFiles::setSources(const QStringList &paths)
{
    QStringList messages;
    auto report = [&](const QString &path, const QString &message) {
        if (!this->reported.contains(path)) {
            this->reported.append(path);
            messages.append(message);
        }
    };

    this->sources.clear();
    for (const QString &path : paths) {
        const QFileInfo info(path);
        if (info.isDir()) {
            this->sources.append({ cleanAbsolutePath(path), nullptr });
            continue;
        }
        if (!info.isFile()) {
            report(path, QString("%1 does not exist.").arg(QDir::toNativeSeparators(path)));
            continue;
        }
        QString error;
        MpqArchive *archive = MpqArchive::isMpqPath(path) ? this->openArchive(path, error) : nullptr;
        if (archive == nullptr) {
            report(path, error.isEmpty() ? QString("%1 is not an MPQ archive.").arg(QDir::toNativeSeparators(path)) : error);
            continue;
        }
        this->sources.append({ cleanAbsolutePath(archive->extractFolder()), archive });
    }
    return messages;
}

bool GameFiles::hasSources() const
{
    return !this->sources.isEmpty();
}

int GameFiles::loadOrder(const QString &path)
{
    const QString name = QFileInfo(path).fileName().toLower();
    if (name == "diabdat.mpq" || name == "spawn.mpq") {
        return 0;
    }
    if (name == "hellfire.mpq" || (name.startsWith("hf") && name.endsWith(".mpq"))) {
        return 1;
    }
    return 2;
}

QStringList GameFiles::files() const
{
    QStringList result;
    QSet<QString> seen;
    auto add = [&](const QString &file) {
        if (!seen.contains(file.toLower())) {
            seen.insert(file.toLower());
            result.append(file);
        }
    };
    for (const Source &source : this->sources) {
        if (source.archive != nullptr) {
            for (const QString &file : source.archive->files()) {
                add(file);
            }
            continue;
        }
        const QDir root(source.root);
        QDirIterator it(source.root, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            add(root.relativeFilePath(it.next()));
        }
    }
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(result.begin(), result.end(), [&collator](const QString &a, const QString &b) { return collator.compare(a, b) < 0; });
    return result;
}

QString GameFiles::findForOpening(const QString &relativePath, QString &error)
{
    for (const Source &source : this->sources) {
        if (source.archive == nullptr) {
            const QString path = resolvePath(source.root, relativePath);
            if (!path.isEmpty()) {
                return path;
            }
        } else if (source.archive->hasFile(relativePath)) {
            return source.archive->extractForOpening(relativePath, error);
        }
    }
    error = QString("%1 is in none of the MPQs.").arg(QDir::toNativeSeparators(relativePath));
    return QString();
}

QString GameFiles::find(const QString &relativePath)
{
    for (const Source &source : this->sources) {
        if (source.archive == nullptr) {
            const QString path = resolvePath(source.root, relativePath);
            if (!path.isEmpty()) {
                return path;
            }
            continue;
        }
        // a file that can not be read is left to the next source
        QString error;
        const QString path = source.archive->extractFile(relativePath, error);
        if (!path.isEmpty()) {
            return path;
        }
    }
    return QString();
}

QString GameFiles::resolve(const QString &root, const QString &relativePath)
{
    const QString cleanRoot = cleanAbsolutePath(root);
    const bool isSourceRoot = std::any_of(this->sources.begin(), this->sources.end(), [&cleanRoot](const Source &source) { return source.root == cleanRoot; });
    if (!isSourceRoot) {
        const QString path = resolvePath(root, relativePath);
        if (!path.isEmpty()) {
            return path;
        }
    }
    return this->find(relativePath);
}

QStringList GameFiles::list(const QString &folder, const QString &suffix)
{
    const QString prefix = folder.isEmpty() || folder.endsWith('/') ? folder : folder + "/";
    QStringList result;
    QSet<QString> names;
    for (const Source &source : this->sources) {
        QStringList files;
        if (source.archive == nullptr) {
            const QString dir = prefix.isEmpty() ? source.root : resolvePath(source.root, prefix.left(prefix.length() - 1));
            if (dir.isEmpty()) {
                continue;
            }
            const QFileInfoList entries = QDir(dir).entryInfoList(QDir::Files, QDir::Name | QDir::IgnoreCase);
            for (const QFileInfo &entry : entries) {
                if (entry.suffix().compare(suffix, Qt::CaseInsensitive) == 0) {
                    files.append(entry.filePath());
                }
            }
        } else {
            for (const QString &file : source.archive->files()) {
                if (file.startsWith(prefix, Qt::CaseInsensitive) && file.indexOf('/', prefix.length()) < 0 && QFileInfo(file).suffix().compare(suffix, Qt::CaseInsensitive) == 0) {
                    QString error;
                    const QString path = source.archive->extractFile(file, error);
                    if (!path.isEmpty()) {
                        files.append(path);
                    }
                }
            }
        }
        for (const QString &file : files) {
            const QString name = QFileInfo(file).fileName().toLower();
            if (!names.contains(name)) {
                names.insert(name);
                result.append(file);
            }
        }
    }
    return result;
}

QString GameFiles::relativePath(const QString &path) const
{
    const QString cleanPath = cleanAbsolutePath(path);
    for (const Source &source : this->sources) {
        if (cleanPath.startsWith(source.root + "/")) {
            return cleanPath.mid(source.root.length() + 1);
        }
    }
    return QString();
}
