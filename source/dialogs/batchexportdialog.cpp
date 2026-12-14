#include "batchexportdialog.h"

#include <memory>

#include <QApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QImageWriter>
#include <QJsonArray>
#include <QTemporaryDir>
#include <QVBoxLayout>

#include "config/config.h"
#include "convert/convert.h"
#include "gamedata/gamedata.h"
#include "mpq/gamefiles.h"
#include "mpq/mpqarchive.h"
#include "palette/d1pal.h"

namespace {

// Shows the messages and the progress of the shared conversions in the dialog
class DialogLog : public Convert::Log {
public:
    explicit DialogLog(BatchExportDialog *dialog)
        : dialog(dialog)
    {
    }

    void info(const QString &text) override
    {
        this->dialog->appendLog(text);
    }

    void warn(const QString &text) override
    {
        this->dialog->appendLog("Warning: " + text);
    }

    bool progress(int done, int total) override
    {
        return this->dialog->updateProgress(done, total);
    }

private:
    BatchExportDialog *dialog;
};

} // namespace

BatchExportDialog::BatchExportDialog(QWidget *parent)
    : QDialog(parent)
{
    this->resize(640, 480);
    this->setModal(true);
    auto *layout = new QVBoxLayout(this);

    auto *pathsGroupBox = new QGroupBox("Files");
    auto *pathsLayout = new QFormLayout(pathsGroupBox);
    auto *sourceLayout = new QHBoxLayout();
    this->sourceEdit = new QLineEdit();
    this->sourceEdit->setPlaceholderText("DIABDAT.MPQ or the folder it is extracted to");
    this->sourceFolderButton = new QPushButton("Folder...");
    this->sourceMpqButton = new QPushButton("MPQ...");
    sourceLayout->addWidget(this->sourceEdit);
    sourceLayout->addWidget(this->sourceFolderButton);
    sourceLayout->addWidget(this->sourceMpqButton);
    pathsLayout->addRow("Source:", sourceLayout);
    this->hellfireWidget = new QWidget();
    auto *hellfireLayout = new QHBoxLayout(this->hellfireWidget);
    hellfireLayout->setContentsMargins(0, 0, 0, 0);
    this->hellfireEdit = new QLineEdit();
    this->hellfireEdit->setPlaceholderText("HELLFIRE.MPQ or the folder it is extracted to (optional)");
    this->hellfireEdit->setToolTip("The crypt, the hive and the town of Hellfire are in HELLFIRE.MPQ");
    auto *hellfireFolderButton = new QPushButton("Folder...");
    auto *hellfireMpqButton = new QPushButton("MPQ...");
    hellfireLayout->addWidget(this->hellfireEdit);
    hellfireLayout->addWidget(hellfireFolderButton);
    hellfireLayout->addWidget(hellfireMpqButton);
    this->hellfireLabel = new QLabel("Hellfire:");
    pathsLayout->addRow(this->hellfireLabel, this->hellfireWidget);
    this->modWidget = new QWidget();
    auto *modLayout = new QHBoxLayout(this->modWidget);
    modLayout->setContentsMargins(0, 0, 0, 0);
    this->modEdit = new QLineEdit();
    this->modEdit->setPlaceholderText("The folder or MPQ of a mod (optional)");
    this->modEdit->setToolTip("The files of the mod are used over the ones of the game, as the game does");
    auto *modFolderButton = new QPushButton("Folder...");
    auto *modMpqButton = new QPushButton("MPQ...");
    modLayout->addWidget(this->modEdit);
    modLayout->addWidget(modFolderButton);
    modLayout->addWidget(modMpqButton);
    this->modLabel = new QLabel("Mod:");
    pathsLayout->addRow(this->modLabel, this->modWidget);
    auto *outputLayout = new QHBoxLayout();
    this->outputEdit = new QLineEdit();
    this->outputButton = new QPushButton("Browse...");
    outputLayout->addWidget(this->outputEdit);
    outputLayout->addWidget(this->outputButton);
    pathsLayout->addRow("Output folder:", outputLayout);
    layout->addWidget(pathsGroupBox);

    this->settingsGroupBox = new QGroupBox("Settings");
    auto *settingsLayout = new QHBoxLayout(this->settingsGroupBox);
    this->formatLabel = new QLabel("Format:");
    this->formatComboBox = new QComboBox();
    QStringList formats;
    for (const QByteArray &format : QImageWriter::supportedImageFormats()) {
        formats.append(QString(format).toUpper());
    }
    // GIF is written by D1Gif (Qt can only read it)
    if (!formats.contains("GIF")) {
        formats.append("GIF");
        formats.sort();
    }
    this->formatComboBox->addItems(formats);
    this->formatComboBox->setCurrentText("PNG");
    this->levelsCheckBox = new QCheckBox("Levels");
    this->levelsCheckBox->setChecked(true);
    this->levelsCheckBox->setToolTip("The images of the level tilesets (town_til.png, l1_til.png ... l6_til.png)");
    this->monstersCheckBox = new QCheckBox("Monsters");
    this->monstersCheckBox->setChecked(true);
    this->monstersCheckBox->setToolTip("monsters.png and monsters.tsx");
    this->objectsCheckBox = new QCheckBox("Objects");
    this->objectsCheckBox->setChecked(true);
    this->objectsCheckBox->setToolTip("objects.png and objects.tsx");
    this->dunFilesCheckBox = new QCheckBox("DUN files");
    this->dunFilesCheckBox->setChecked(true);
    this->dunFilesCheckBox->setToolTip("The DUN files of the game, copied to the levels folder of the kit. Files that are already there are kept.");
    settingsLayout->addWidget(this->formatLabel);
    settingsLayout->addWidget(this->formatComboBox);
    settingsLayout->addWidget(this->levelsCheckBox);
    settingsLayout->addWidget(this->monstersCheckBox);
    settingsLayout->addWidget(this->objectsCheckBox);
    settingsLayout->addWidget(this->dunFilesCheckBox);
    settingsLayout->addStretch();
    layout->addWidget(this->settingsGroupBox);

    this->statusLabel = new QLabel();
    layout->addWidget(this->statusLabel);
    this->progressBar = new QProgressBar();
    layout->addWidget(this->progressBar);
    this->logEdit = new QPlainTextEdit();
    this->logEdit->setReadOnly(true);
    this->logEdit->setLineWrapMode(QPlainTextEdit::NoWrap);
    layout->addWidget(this->logEdit);

    this->buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    this->exportButton = this->buttons->addButton("Export", QDialogButtonBox::AcceptRole);
    layout->addWidget(this->buttons);

    QObject::connect(this->sourceFolderButton, &QPushButton::clicked, this, &BatchExportDialog::browseSourceFolder);
    QObject::connect(this->sourceMpqButton, &QPushButton::clicked, this, &BatchExportDialog::browseSourceMpq);
    QObject::connect(this->sourceEdit, &QLineEdit::editingFinished, this, &BatchExportDialog::suggestHellfireSource);
    QObject::connect(hellfireFolderButton, &QPushButton::clicked, this, &BatchExportDialog::browseHellfireFolder);
    QObject::connect(hellfireMpqButton, &QPushButton::clicked, this, &BatchExportDialog::browseHellfireMpq);
    QObject::connect(modFolderButton, &QPushButton::clicked, this, &BatchExportDialog::browseModFolder);
    QObject::connect(modMpqButton, &QPushButton::clicked, this, &BatchExportDialog::browseModMpq);
    QObject::connect(this->outputButton, &QPushButton::clicked, this, &BatchExportDialog::browseOutput);
    QObject::connect(this->exportButton, &QPushButton::clicked, this, &BatchExportDialog::run);
    QObject::connect(this->buttons, &QDialogButtonBox::rejected, this, &BatchExportDialog::reject);
}

void BatchExportDialog::initialize(Mode m, const GameData *gd, const QString &defaultSource)
{
    if (this->running) {
        return;
    }
    this->mode = m;
    this->gameData = gd;
    // the MPQs of Manage MPQs: the game, Hellfire, and the mod over them
    QString diablo;
    QString hellfire;
    QString mod;
    const QJsonArray sources = Config::value("GameFiles").toArray();
    for (int i = 0; i < sources.count(); i++) {
        const QString source = sources[i].toString();
        const int order = GameFiles::loadOrder(source);
        if (order == 0 && diablo.isEmpty()) {
            diablo = source;
        } else if (QFileInfo(source).fileName().compare("hellfire.mpq", Qt::CaseInsensitive) == 0 && hellfire.isEmpty()) {
            hellfire = source;
        } else if (order == 2 && i == 0) {
            mod = source;
        }
    }
    if (this->sourceEdit->text().isEmpty()) {
        this->sourceEdit->setText(QDir::toNativeSeparators(!diablo.isEmpty() ? diablo : defaultSource));
    }
    if (this->hellfireEdit->text().isEmpty()) {
        this->hellfireEdit->setText(QDir::toNativeSeparators(hellfire));
    }
    if (this->modEdit->text().isEmpty()) {
        this->modEdit->setText(QDir::toNativeSeparators(mod));
    }
    this->suggestHellfireSource();

    const bool allGraphics = this->mode == Mode::AllGraphics;
    this->setWindowTitle(allGraphics ? "Export All Graphics" : "Export Tiled Tilesets");
    this->formatLabel->setVisible(allGraphics);
    this->formatComboBox->setVisible(allGraphics);
    this->hellfireLabel->setVisible(!allGraphics);
    this->hellfireWidget->setVisible(!allGraphics);
    this->modLabel->setVisible(!allGraphics);
    this->modWidget->setVisible(!allGraphics);
    this->levelsCheckBox->setVisible(!allGraphics);
    this->monstersCheckBox->setVisible(!allGraphics);
    this->objectsCheckBox->setVisible(!allGraphics);
    this->dunFilesCheckBox->setVisible(!allGraphics);
    this->statusLabel->setText(allGraphics
            ? "Writes every CEL, CL2, CLX and PCX file as an image in the same folder structure, each drawn with the palette it is shown with when opened."
            : "Writes the tilesets of the Tiled level editing kit from the graphics of the game, and copies the DUN files of the game into it. Select the folder of the kit (or its tilesets folder) as the output.");
    this->statusLabel->setWordWrap(true);
    this->progressBar->reset();
    this->logEdit->clear();
}

void BatchExportDialog::appendLog(const QString &text)
{
    this->logEdit->appendPlainText(text);
}

bool BatchExportDialog::updateProgress(int done, int total)
{
    this->progressBar->setRange(0, total);
    this->progressBar->setValue(done);
    QApplication::processEvents();
    return !this->canceled;
}

void BatchExportDialog::reject()
{
    // while exporting, closing the dialog cancels the export
    if (this->running) {
        this->canceled = true;
        return;
    }
    QDialog::reject();
}

void BatchExportDialog::browseSourceFolder()
{
    const QString path = QFileDialog::getExistingDirectory(this, "Select Game Folder", this->sourceEdit->text(), QFileDialog::ShowDirsOnly);
    if (!path.isEmpty()) {
        this->sourceEdit->setText(QDir::toNativeSeparators(path));
    }
}

void BatchExportDialog::browseSourceMpq()
{
    const QString path = QFileDialog::getOpenFileName(this, "Select MPQ", this->sourceEdit->text(), "MPQ Files (*.mpq *.MPQ)");
    if (!path.isEmpty()) {
        this->sourceEdit->setText(QDir::toNativeSeparators(path));
        this->suggestHellfireSource();
    }
}

void BatchExportDialog::browseHellfireFolder()
{
    const QString path = QFileDialog::getExistingDirectory(this, "Select Hellfire Folder", this->hellfireEdit->text(), QFileDialog::ShowDirsOnly);
    if (!path.isEmpty()) {
        this->hellfireEdit->setText(QDir::toNativeSeparators(path));
    }
}

void BatchExportDialog::browseHellfireMpq()
{
    QString dir = this->hellfireEdit->text();
    if (dir.isEmpty()) {
        dir = QFileInfo(QDir::fromNativeSeparators(this->sourceEdit->text())).absolutePath();
    }
    const QString path = QFileDialog::getOpenFileName(this, "Select HELLFIRE.MPQ", dir, "MPQ Files (*.mpq *.MPQ)");
    if (!path.isEmpty()) {
        this->hellfireEdit->setText(QDir::toNativeSeparators(path));
    }
}

void BatchExportDialog::browseModFolder()
{
    const QString path = QFileDialog::getExistingDirectory(this, "Select Mod Folder", this->modEdit->text(), QFileDialog::ShowDirsOnly);
    if (!path.isEmpty()) {
        this->modEdit->setText(QDir::toNativeSeparators(path));
    }
}

void BatchExportDialog::browseModMpq()
{
    const QString path = QFileDialog::getOpenFileName(this, "Select the MPQ of the Mod", this->modEdit->text(), "MPQ Files (*.mpq *.MPQ)");
    if (!path.isEmpty()) {
        this->modEdit->setText(QDir::toNativeSeparators(path));
    }
}

void BatchExportDialog::suggestHellfireSource()
{
    const QString source = QDir::fromNativeSeparators(this->sourceEdit->text().trimmed());
    if (!this->hellfireEdit->text().trimmed().isEmpty() || !QFileInfo(source).isFile()) {
        return;
    }
    const QFileInfoList entries = QFileInfo(source).dir().entryInfoList(QDir::Files);
    for (const QFileInfo &entry : entries) {
        if (entry.fileName().compare("hellfire.mpq", Qt::CaseInsensitive) == 0) {
            this->hellfireEdit->setText(QDir::toNativeSeparators(entry.filePath()));
            return;
        }
    }
}

void BatchExportDialog::browseOutput()
{
    const QString path = QFileDialog::getExistingDirectory(this, "Select Output Folder", this->outputEdit->text(), QFileDialog::ShowDirsOnly);
    if (!path.isEmpty()) {
        this->outputEdit->setText(QDir::toNativeSeparators(path));
    }
}

void BatchExportDialog::setRunning(bool r)
{
    this->running = r;
    this->canceled = false;
    for (QWidget *widget : { static_cast<QWidget *>(this->sourceEdit), static_cast<QWidget *>(this->sourceFolderButton),
             static_cast<QWidget *>(this->sourceMpqButton), static_cast<QWidget *>(this->hellfireWidget), static_cast<QWidget *>(this->modWidget), static_cast<QWidget *>(this->outputEdit),
             static_cast<QWidget *>(this->outputButton), static_cast<QWidget *>(this->settingsGroupBox),
             static_cast<QWidget *>(this->exportButton) }) {
        widget->setEnabled(!r);
    }
    this->buttons->button(QDialogButtonBox::Close)->setText(r ? "Cancel" : "Close");
}

void BatchExportDialog::run()
{
    const QString source = QDir::fromNativeSeparators(this->sourceEdit->text().trimmed());
    const QString output = QDir::fromNativeSeparators(this->outputEdit->text().trimmed());
    const bool tiled = this->mode == Mode::TiledTilesets;
    const QString hellfire = tiled ? QDir::fromNativeSeparators(this->hellfireEdit->text().trimmed()) : QString();
    const QString mod = tiled ? QDir::fromNativeSeparators(this->modEdit->text().trimmed()) : QString();
    Convert::TiledKitParts parts;
    parts.levels = this->levelsCheckBox->isChecked();
    parts.monsters = this->monstersCheckBox->isChecked();
    parts.objects = this->objectsCheckBox->isChecked();
    parts.dunFiles = this->dunFilesCheckBox->isChecked();

    this->logEdit->clear();
    this->progressBar->reset();
    this->setRunning(true);
    DialogLog log(this);
    bool finished = false;
    try {
        if (source.isEmpty() || !QFileInfo::exists(source)) {
            Convert::fail("Select DIABDAT.MPQ or the folder it is extracted to as the source.");
        }
        if (output.isEmpty()) {
            Convert::fail("Select the output folder.");
        }
        if (QFileInfo(output).exists() && !QFileInfo(output).isDir()) {
            Convert::fail(QDir::toNativeSeparators(output) + " is a file, select a folder as the output.");
        }
        if (tiled && !parts.levels && !parts.monsters && !parts.objects && !parts.dunFiles) {
            Convert::fail("Select what to export.");
        }
        if (!hellfire.isEmpty() && !QFileInfo::exists(hellfire)) {
            Convert::fail(QDir::toNativeSeparators(hellfire) + " does not exist, select HELLFIRE.MPQ or the folder it is extracted to.");
        }
        if (!mod.isEmpty() && !QFileInfo::exists(mod)) {
            Convert::fail(QDir::toNativeSeparators(mod) + " does not exist, select the folder or the MPQ of the mod.");
        }

        // an MPQ is extracted to a temporary folder, the files the export needs only
        std::unique_ptr<MpqArchive> mpq;
        std::unique_ptr<MpqArchive> hellfireMpq;
        int readErrors = 0;
        int hellfireReadErrors = 0;
        auto extract = [&](const QString &path, const std::function<bool(const QString &)> &wanted, std::unique_ptr<MpqArchive> &archive, int &errors) {
            if (!QFileInfo(path).isFile()) {
                return path;
            }
            if (!MpqArchive::isMpqPath(path)) {
                Convert::fail(QDir::toNativeSeparators(path) + " is not an MPQ archive.");
            }
            this->statusLabel->setText("Extracting the files of " + QFileInfo(path).fileName() + "...");
            int extractedFiles;
            archive = Convert::extractMpq(path, wanted, log, &extractedFiles, &errors);
            return archive->extractFolder();
        };
        QString sourceName = QDir::toNativeSeparators(source);
        QString hellfireName = QDir::toNativeSeparators(hellfire);
        QString folder;
        QString hellfireFolder;
        // with a mod, the files of the game and the mod are merged, as the game sees them
        std::unique_ptr<QTemporaryDir> merged;
        if (!mod.isEmpty()) {
            this->statusLabel->setText("Merging the files of the mod with the ones of the game...");
            QStringList sources = { source };
            if (!hellfire.isEmpty()) {
                sources.append(hellfire);
            }
            sources.append(mod);
            merged = Convert::mergeSources(
                sources, [&parts](const QString &file) { return Convert::isTiledKitFile(file, false, parts) || Convert::isTiledKitFile(file, true, parts); }, log, &readErrors);
            folder = merged->path();
            hellfireFolder = hellfire.isEmpty() ? QString() : folder;
            const QString modName = QDir::toNativeSeparators(mod);
            sourceName = QString("%1 with %2").arg(sourceName, modName);
            hellfireName = QString("%1 with %2").arg(hellfireName, modName);
        } else {
            folder = extract(
                source, [&](const QString &file) {
                    if (!tiled) {
                        return Convert::isExportAllFile(file);
                    }
                    return Convert::isTiledKitFile(file, false, parts);
                },
                mpq, readErrors);
            if (tiled && (parts.levels || parts.dunFiles) && !hellfire.isEmpty()) {
                hellfireFolder = extract(
                    hellfire, [&parts](const QString &file) { return Convert::isTiledKitFile(file, true, parts); }, hellfireMpq, hellfireReadErrors);
            }
        }

        if (tiled) {
            this->statusLabel->setText("Exporting the tilesets...");
            Convert::writeTiledKit(folder, sourceName, hellfireFolder, hellfireName, output, parts, *this->gameData, log);
        } else {
            this->exportAll(folder, sourceName, output);
        }
        if (readErrors != 0) {
            log.warn(QString("%1 file(s) could not be read from %2.").arg(readErrors).arg(sourceName));
        }
        if (hellfireReadErrors != 0) {
            log.warn(QString("%1 file(s) could not be read from %2.").arg(hellfireReadErrors).arg(hellfireName));
        }
        this->statusLabel->setText("Export finished.");
        finished = true;
    } catch (const Convert::Canceled &) {
        this->appendLog("Export canceled.");
        this->statusLabel->setText("Export canceled.");
    } catch (const Convert::Error &e) {
        this->appendLog("Error: " + e.message());
        this->statusLabel->setText("Export failed: " + e.message());
    }
    this->progressBar->setRange(0, 1);
    this->progressBar->setValue(finished ? 1 : 0);
    this->setRunning(false);
}

void BatchExportDialog::exportAll(const QString &folder, const QString &sourceName, const QString &output)
{
    this->statusLabel->setText("Exporting the graphics of " + QFileInfo(sourceName).fileName() + "...");
    const QString extension = this->formatComboBox->currentText().toLower();
    const QDir folderDir(folder);
    auto paletteName = [&folderDir](D1Pal *pal) {
        const QString path = pal->getFilePath();
        return path.startsWith(':') ? QString("the built-in palette") : QDir::toNativeSeparators(folderDir.relativeFilePath(path));
    };

    DialogLog log(this);
    const Convert::ExportAllResult result = Convert::exportAll(folder, sourceName, output, extension, nullptr, *this->gameData, log, [&](const Convert::ExportedFile &file) {
        const QString relativePath = QDir::toNativeSeparators(file.relativePath);
        switch (file.kind) {
        case Convert::ExportedFile::Kind::Tileset:
            this->appendLog(QString("%1: %2 megatile(s) with %3").arg(relativePath).arg(file.count).arg(paletteName(file.palette)));
            break;
        case Convert::ExportedFile::Kind::Sheet:
            this->appendLog(QString("%1: %2 frame(s) in %3 group(s) with %4").arg(relativePath).arg(file.count).arg(file.groups).arg(paletteName(file.palette)));
            break;
        case Convert::ExportedFile::Kind::Folder:
            this->appendLog(QString("%1: %2 frame(s) in %3 group(s) with %4, written to a folder: %5").arg(relativePath).arg(file.count).arg(file.groups).arg(paletteName(file.palette), file.problem));
            break;
        }
    });

    this->appendLog(QString("Wrote %1 sheet(s) and %2 folder(s) of frames to %3.").arg(result.sheets).arg(result.folders).arg(QDir::toNativeSeparators(output)));
    if (result.failed != 0) {
        Convert::fail(QString("%1 of %2 file(s) could not be exported.").arg(result.failed).arg(result.files));
    }
}
