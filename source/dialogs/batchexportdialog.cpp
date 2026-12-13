#include "batchexportdialog.h"

#include <memory>

#include <QApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QImageWriter>
#include <QVBoxLayout>

#include "convert/convert.h"
#include "convert/tiledtilesets.h"
#include "gamedata/gamedata.h"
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
    this->monstersCheckBox = new QCheckBox("Monsters");
    this->monstersCheckBox->setChecked(true);
    this->monstersCheckBox->setToolTip("monsters.png and monsters.tsx");
    this->objectsCheckBox = new QCheckBox("Objects");
    this->objectsCheckBox->setChecked(true);
    this->objectsCheckBox->setToolTip("objects.png and objects.tsx");
    settingsLayout->addWidget(this->formatLabel);
    settingsLayout->addWidget(this->formatComboBox);
    settingsLayout->addWidget(this->monstersCheckBox);
    settingsLayout->addWidget(this->objectsCheckBox);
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
    if (this->sourceEdit->text().isEmpty()) {
        this->sourceEdit->setText(QDir::toNativeSeparators(defaultSource));
    }

    const bool allGraphics = this->mode == Mode::AllGraphics;
    this->setWindowTitle(allGraphics ? "Export All Graphics" : "Export Tiled Tilesets");
    this->formatLabel->setVisible(allGraphics);
    this->formatComboBox->setVisible(allGraphics);
    this->monstersCheckBox->setVisible(!allGraphics);
    this->objectsCheckBox->setVisible(!allGraphics);
    this->statusLabel->setText(allGraphics
            ? "Writes every CEL, CL2, CLX and PCX file as an image in the same folder structure, each drawn with the palette it is shown with when opened."
            : "Writes the monster and object tilesets of the Tiled setup in diasurgical/modding-tools.");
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
             static_cast<QWidget *>(this->sourceMpqButton), static_cast<QWidget *>(this->outputEdit),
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
        if (this->mode == Mode::TiledTilesets && !this->monstersCheckBox->isChecked() && !this->objectsCheckBox->isChecked()) {
            Convert::fail("Select the tilesets to export.");
        }

        // an MPQ is extracted to a temporary folder, the files the export needs only
        std::unique_ptr<MpqArchive> mpq;
        QString folder = source;
        const QString sourceName = QDir::toNativeSeparators(source);
        int readErrors = 0;
        if (QFileInfo(source).isFile()) {
            if (!MpqArchive::isMpqPath(source)) {
                Convert::fail(sourceName + " is not an MPQ archive.");
            }
            this->statusLabel->setText("Extracting the files of " + QFileInfo(source).fileName() + "...");
            const bool monsters = this->monstersCheckBox->isChecked();
            const bool objects = this->objectsCheckBox->isChecked();
            auto wanted = [this, monsters, objects](const QString &file) {
                if (this->mode == Mode::AllGraphics) {
                    return Convert::isExportAllFile(file);
                }
                return (monsters && file.startsWith("monsters/", Qt::CaseInsensitive)) || (objects && file.startsWith("objects/", Qt::CaseInsensitive));
            };
            int extractedFiles;
            mpq = Convert::extractMpq(source, wanted, log, &extractedFiles, &readErrors);
            folder = mpq->extractFolder();
        }

        if (this->mode == Mode::AllGraphics) {
            this->exportAll(folder, sourceName, output);
        } else {
            this->exportTiledTilesets(folder, sourceName, output);
        }
        if (readErrors != 0) {
            log.warn(QString("%1 file(s) could not be read from %2.").arg(readErrors).arg(sourceName));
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

void BatchExportDialog::exportTiledTilesets(const QString &folder, const QString &sourceName, const QString &output)
{
    D1Pal pal;
    pal.load(D1Pal::DEFAULT_PATH);
    if (!QDir().mkpath(output)) {
        Convert::fail("Failed to create folder " + QDir::toNativeSeparators(output));
    }
    const QString usage = "Select DIABDAT.MPQ or the folder it is extracted to as the source.";

    DialogLog log(this);
    if (this->monstersCheckBox->isChecked()) {
        this->statusLabel->setText("Exporting the monster tileset...");
        const QString probe = Convert::monstersProbe(*this->gameData);
        if (probe.isEmpty()) {
            Convert::fail(QString("The game data (%1) has no monster tiles.").arg(this->gameData->name));
        }
        const QString gameFolder = Convert::findGameFolder(folder, probe);
        if (gameFolder.isEmpty()) {
            Convert::fail(QString("No monster graphics found in %1. %2").arg(sourceName, usage));
        }
        const QString outputPath = output + "/" + TiledTilesets::MONSTERS_NAME + ".png";
        const Convert::TiledTilesetResult result = Convert::writeMonsterTileset(gameFolder, sourceName, outputPath, *this->gameData, &pal, 0, log);
        this->appendLog(QString("Wrote %1: %2 monster(s), and the Tiled tileset %3.").arg(QDir::toNativeSeparators(outputPath)).arg(result.drawn).arg(QDir::toNativeSeparators(result.tsxPath)));
    }
    if (this->objectsCheckBox->isChecked()) {
        this->statusLabel->setText("Exporting the object tileset...");
        const QString probe = Convert::objectsProbe(*this->gameData);
        if (probe.isEmpty()) {
            Convert::fail(QString("The game data (%1) has no object tiles.").arg(this->gameData->name));
        }
        const QString gameFolder = Convert::findGameFolder(folder, probe);
        if (gameFolder.isEmpty()) {
            Convert::fail(QString("No object graphics found in %1. %2").arg(sourceName, usage));
        }
        const QString outputPath = output + "/" + TiledTilesets::OBJECTS_NAME + ".png";
        const Convert::TiledTilesetResult result = Convert::writeObjectTileset(gameFolder, sourceName, outputPath, *this->gameData, &pal, 0, log);
        this->appendLog(QString("Wrote %1: %2 object(s), and the Tiled tileset %3.").arg(QDir::toNativeSeparators(outputPath)).arg(result.drawn).arg(QDir::toNativeSeparators(result.tsxPath)));
    }
}
