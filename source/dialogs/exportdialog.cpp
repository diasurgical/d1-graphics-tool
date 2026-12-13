#include "exportdialog.h"

#include <QDir>
#include <QFileDialog>
#include <QImageWriter>
#include <QMessageBox>
#include <QPainter>
#include <QStandardItemModel>
#include <algorithm>
#include <stdexcept>

#include "convert/convert.h"
#include "d1formats/d1gif.h"
#include "d1formats/d1pcx.h"
#include "ui_exportdialog.h"

ExportDialog::ExportDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ExportDialog())
{
    ui->setupUi(this);
}

ExportDialog::~ExportDialog()
{
    delete ui;
}

void ExportDialog::initialize(D1Gfx *g, D1Min *m, D1Til *t, D1Sol *s, D1Amp *a, const GameData *gd)
{
    this->gfx = g;
    this->min = m;
    this->til = t;
    this->sol = s;
    this->amp = a;
    this->gameData = gd;

    // initialize the format combobox
    QList<QByteArray> formats = QImageWriter::supportedImageFormats();
    QStringList formatTxts;
    for (QByteArray &format : formats) {
        QString fmt = format;
        formatTxts.append(fmt.toUpper());
    }
    // GIF is written by D1Gif (Qt can only read it)
    if (!formatTxts.contains("GIF")) {
        formatTxts.append("GIF");
        formatTxts.sort();
    }
    // - remember the last selected format
    QComboBox *fmtBox = this->ui->formatComboBox;
    QString lastFmt = fmtBox->currentText();
    if (lastFmt.isEmpty()) {
        lastFmt = "PNG";
    }
    fmtBox->clear();
    fmtBox->addItems(formatTxts);
    fmtBox->setCurrentIndex(fmtBox->findText(lastFmt));

    // initialize content type
    bool isTileset = this->gfx->isTileset();
    this->ui->contentTypeComboBox->setEnabled(isTileset);
    if (!isTileset) {
        this->ui->contentTypeComboBox->setCurrentIndex(0);
    }

    // the special frames of another tileset do not apply, offer the ones next to this tileset instead
    if (isTileset && this->gfx->getFilePath() != this->specialsTilesetPath) {
        this->specialsTilesetPath = this->gfx->getFilePath();
        QString specialsPath;
        if (!this->specialsTilesetPath.isEmpty()) {
            specialsPath = Convert::defaultSpecialsPath(this->specialsTilesetPath);
        }
        this->ui->specialsEdit->setText(QFileInfo::exists(specialsPath) ? specialsPath : QString());
        this->ui->specialsMapEdit->clear();
    }

    this->updateOptions();
}

QString ExportDialog::getFileFormatExtension()
{
    return "." + this->ui->formatComboBox->currentText().toLower();
}

bool ExportDialog::isGifFormat()
{
    return this->ui->formatComboBox->currentText() == "GIF";
}

void ExportDialog::updateOptions()
{
    // animations are only possible for frames exported as GIF
    bool canAnimate = this->isGifFormat() && this->ui->contentTypeComboBox->currentIndex() == 0;

    QComboBox *placementBox = this->ui->contentPlacementComboBox;
    auto *model = qobject_cast<QStandardItemModel *>(placementBox->model());
    model->item(EXPORT_PLACEMENT_ANIMATED)->setEnabled(canAnimate);
    if (!canAnimate && placementBox->currentIndex() == EXPORT_PLACEMENT_ANIMATED) {
        placementBox->setCurrentIndex(0);
    }

    this->ui->frameDelaySpinBox->setEnabled(placementBox->currentIndex() == EXPORT_PLACEMENT_ANIMATED);

    // the special frames are drawn over the tiles as they look in game
    const bool canDrawSpecials = this->ui->contentTypeComboBox->currentIndex() == EXPORT_TYPE_TILES_25D;
    this->ui->specialsCheckBox->setEnabled(canDrawSpecials);
    const bool drawSpecials = canDrawSpecials && this->ui->specialsCheckBox->isChecked();
    this->ui->specialsFieldsWidget->setEnabled(drawSpecials);
    this->ui->specialsMapLabel->setEnabled(drawSpecials);
    this->ui->specialsMapFieldsWidget->setEnabled(drawSpecials);
}

void ExportDialog::on_specialsCheckBox_toggled(bool checked)
{
    (void)checked;
    this->updateOptions();
}

void ExportDialog::on_specialsBrowseButton_clicked()
{
    QString path = QFileDialog::getOpenFileName(this, "Select Special CEL", this->ui->specialsEdit->text(), "CEL Files (*.cel *.CEL)");
    if (!path.isEmpty()) {
        this->ui->specialsEdit->setText(path);
    }
}

void ExportDialog::on_specialsMapBrowseButton_clicked()
{
    QString path = QFileDialog::getOpenFileName(this, "Select Special Frame Map", this->ui->specialsMapEdit->text(), "Text Files (*.txt);;All Files (*)");
    if (!path.isEmpty()) {
        this->ui->specialsMapEdit->setText(path);
    }
}

void ExportDialog::on_formatComboBox_currentIndexChanged(int)
{
    this->updateOptions();
}

void ExportDialog::on_contentTypeComboBox_currentIndexChanged(int)
{
    this->updateOptions();
}

void ExportDialog::on_contentPlacementComboBox_currentIndexChanged(int)
{
    this->updateOptions();
}

bool ExportDialog::isPcxFormat()
{
    return this->ui->formatComboBox->currentText() == "PCX";
}

QImage ExportDialog::getFrameImage(int frameIndex)
{
    // a PCX can keep the palette indices of the frame
    if (this->isPcxFormat()) {
        return this->gfx->getFrameIndexedImage(frameIndex);
    }
    return this->gfx->getFrameImage(frameIndex);
}

bool ExportDialog::saveImage(const QImage &image, const QString &filePath)
{
    if (this->isGifFormat()) {
        return D1Gif::save(filePath, { image });
    }
    if (this->isPcxFormat()) {
        // map the colors to the palette of the graphics
        return D1Pcx::save(filePath, image, this->gfx->getPalette());
    }
    return image.save(filePath);
}

bool ExportDialog::exportFramesAnimation(int frameFrom, int frameTo, const QString &filePath, QProgressDialog &progress, int progressFrom, int progressAmount)
{
    int width = 0;
    int height = 0;
    for (int i = frameFrom; i <= frameTo; i++) {
        width = std::max(this->gfx->getFrameWidth(i), width);
        height = std::max(this->gfx->getFrameHeight(i), height);
    }

    QList<QImage> images;
    for (int i = frameFrom; i <= frameTo; i++) {
        if (progress.wasCanceled()) {
            return false;
        }
        progress.setValue(100 * (i - progressFrom) / progressAmount);

        const QImage frameImage = this->gfx->getFrameImage(i);
        if (frameImage.width() == width && frameImage.height() == height) {
            images.append(frameImage);
            continue;
        }
        // frames of different sizes are aligned to the bottom-left corner, like the game draws them
        QImage image(width, height, QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.drawImage(0, height - frameImage.height(), frameImage);
        painter.end();
        images.append(image);
    }

    if (!D1Gif::save(filePath, images, this->ui->frameDelaySpinBox->value())) {
        throw std::runtime_error("Failed to write " + filePath.toStdString());
    }
    return true;
}

void ExportDialog::on_outputFolderBrowseButton_clicked()
{
    QString selectedDirectory = QFileDialog::getExistingDirectory(
        this, "Select Output Folder", QString(), QFileDialog::ShowDirsOnly);

    if (selectedDirectory.isEmpty())
        return;

    ui->outputFolderEdit->setText(selectedDirectory);
}

bool ExportDialog::exportLevelTiles25D(QProgressDialog &progress)
{
    QString fileName = QFileInfo(this->til->getFilePath()).fileName();

    progress.setLabelText("Exporting " + fileName + " 2.5d level tiles...");

    QString outputFilePathBase = ui->outputFolderEdit->text() + "/" + fileName.replace(".", "_25d_");

    // the special frames the game draws over the tiles
    Convert::SpecialFrames specialFrames;
    const bool drawSpecials = this->ui->specialsCheckBox->isChecked();
    const QString specialsPath = this->ui->specialsEdit->text().trimmed();
    if (drawSpecials) {
        if (specialsPath.isEmpty()) {
            Convert::fail("Select the special CEL of the level to draw its special frames.");
        }
        if (!specialFrames.load(specialsPath, this->ui->specialsMapEdit->text().trimmed(), this->gfx->getFilePath(), *this->gameData, this->gfx->getPalette())) {
            const QString tilesetName = this->gfx->getFilePath().isEmpty() ? QString("the new tileset") : QFileInfo(this->gfx->getFilePath()).fileName();
            Convert::fail(QString("The game data (%1) does not tell which tiles of %2 get which special frames, select a special map.").arg(this->gameData->name, tilesetName));
        }
    }

    int count = this->til->getTileCount();
    int tileFrom = this->ui->contentRangeFromEdit->text().toUInt();
    if (tileFrom != 0) {
        tileFrom--;
    }
    int tileTo = this->ui->contentRangeToEdit->text().toUInt();
    if (tileTo == 0 || tileTo > count) {
        tileTo = count;
    }
    tileTo--;
    int amount = tileTo - tileFrom + 1;
    // nothing to export
    if (amount == 0) {
        return true;
    }

    QList<TileOverlays> tileOverlays;
    for (int i = 0; i < count; i++) {
        tileOverlays.append(drawSpecials && i >= tileFrom && i <= tileTo ? specialFrames.tileOverlays(*this->til, i) : TileOverlays());
    }
    if (specialFrames.missingFrames != 0) {
        this->warnings.append(QString("%1 has only %2 frame(s), %3 special frame(s) are left out.").arg(QDir::toNativeSeparators(specialsPath)).arg(specialFrames.frameCount()).arg(specialFrames.missingFrames));
    }
    auto tileImage = [&](int tileIndex) {
        return this->til->getTileImage(tileIndex, tileOverlays[tileIndex]);
    };

    // single tile
    if (amount == 1 && tileFrom == 0) {
        // one file for the only tile (not indexed)
        QString outputFilePath = outputFilePathBase + this->getFileFormatExtension();
        this->saveImage(tileImage(0), outputFilePath);
        return true;
    }

    // multiple tiles
    if (amount == 1 || this->ui->filesCountComboBox->currentIndex() != 0) {
        // one file for each tile (indexed)
        for (int i = tileFrom; i <= tileTo; i++) {
            if (progress.wasCanceled()) {
                return false;
            }

            progress.setValue(100 * (i - tileFrom) / amount);

            QString outputFilePath = outputFilePathBase
                + QString("%1").arg(i, 4, 10, QChar('0')) + this->getFileFormatExtension();

            this->saveImage(tileImage(i), outputFilePath);
        }
        return true;
    }
    // one file for all tiles
    if (tileFrom != 0 || tileTo < count - 1) {
        outputFilePathBase += QString::number(tileFrom + 1) + "_" + QString::number(tileTo + 1);
    }
    QString outputFilePath = outputFilePathBase + this->getFileFormatExtension();

    unsigned tileWidth = this->min->getSubtileWidth() * 2 * MICRO_WIDTH;
    unsigned tileHeight = this->min->getSubtileHeight() * MICRO_HEIGHT + 32;

    constexpr unsigned TILES_PER_LINE = 8;
    QImage tempOutputImage;
    unsigned tempOutputImageWidth = 0;
    unsigned tempOutputImageHeight = 0;
    int placement = this->ui->contentPlacementComboBox->currentIndex();
    if (placement == 0) { // grouped
        tempOutputImageWidth = tileWidth * TILES_PER_LINE;
        tempOutputImageHeight = tileHeight * ((amount + (TILES_PER_LINE - 1)) / TILES_PER_LINE);
    } else if (placement == 2) { // tiles on one column
        tempOutputImageWidth = tileWidth;
        tempOutputImageHeight = tileHeight * amount;
    } else { // placement == 1 -- tiles on one line
        tempOutputImageWidth = tileWidth * amount;
        tempOutputImageHeight = tileHeight;
    }

    tempOutputImage = QImage(tempOutputImageWidth, tempOutputImageHeight, QImage::Format_ARGB32);
    tempOutputImage.fill(Qt::transparent);

    QPainter painter(&tempOutputImage);

    if (placement == 0) { // grouped
        unsigned dx = 0, dy = 0;
        for (int i = tileFrom; i <= tileTo; i++) {
            if (progress.wasCanceled()) {
                return false;
            }
            progress.setValue(100 * (i - tileFrom) / amount);

            const QImage image = tileImage(i);

            painter.drawImage(dx, dy, image);

            dx += image.width();
            if (dx >= tempOutputImageWidth) {
                dx = 0;
                dy += image.height();
            }
        }
    } else {
        int cursor = 0;
        for (int i = tileFrom; i <= tileTo; i++) {
            if (progress.wasCanceled()) {
                return false;
            }
            progress.setValue(100 * (i - tileFrom) / amount);

            const QImage image = tileImage(i);
            if (placement == 2) { // tiles on one column
                painter.drawImage(0, cursor, image);
                cursor += image.height();
            } else { // placement == 1 -- tiles on one line
                painter.drawImage(cursor, 0, image);
                cursor += image.width();
            }
        }
    }

    painter.end();

    this->saveImage(tempOutputImage, outputFilePath);
    return true;
}

bool ExportDialog::exportLevelTiles(QProgressDialog &progress)
{
    QString fileName = QFileInfo(this->til->getFilePath()).fileName();

    progress.setLabelText("Exporting " + fileName + " flat level tiles...");

    QString outputFilePathBase = ui->outputFolderEdit->text() + "/" + fileName.replace(".", "_flat_");

    int count = this->til->getTileCount();
    int tileFrom = this->ui->contentRangeFromEdit->text().toUInt();
    if (tileFrom != 0) {
        tileFrom--;
    }
    int tileTo = this->ui->contentRangeToEdit->text().toUInt();
    if (tileTo == 0 || tileTo > count) {
        tileTo = count;
    }
    tileTo--;
    int amount = tileTo - tileFrom + 1;
    // nothing to export
    if (amount <= 0) {
        return true;
    }
    // single tile
    if (amount == 1 && tileFrom == 0) {
        // one file for the only tile (not indexed)
        QString outputFilePath = outputFilePathBase + this->getFileFormatExtension();
        this->saveImage(this->til->getFlatTileImage(0), outputFilePath);
        return true;
    }
    // multiple tiles
    if (amount == 1 || this->ui->filesCountComboBox->currentIndex() != 0) {
        // one file for each tile (indexed)
        for (int i = tileFrom; i <= tileTo; i++) {
            if (progress.wasCanceled()) {
                return false;
            }

            progress.setValue(100 * (i - tileFrom) / amount);

            QString outputFilePath = outputFilePathBase
                + QString("%1").arg(i, 4, 10, QChar('0')) + this->getFileFormatExtension();

            this->saveImage(this->til->getFlatTileImage(i), outputFilePath);
        }
        return true;
    }
    // one file for all tiles
    if (tileFrom != 0 || tileTo < count - 1) {
        outputFilePathBase += QString::number(tileFrom + 1) + "_" + QString::number(tileTo + 1);
    }
    QString outputFilePath = outputFilePathBase + this->getFileFormatExtension();

    unsigned tileWidth = this->min->getSubtileWidth() * MICRO_WIDTH * TILE_WIDTH * TILE_HEIGHT;
    unsigned tileHeight = this->min->getSubtileHeight() * MICRO_HEIGHT;

    // If only one file will contain all tiles
    constexpr unsigned TILES_PER_LINE = 4;
    QImage tempOutputImage;
    unsigned tempOutputImageWidth = 0;
    unsigned tempOutputImageHeight = 0;
    int placement = this->ui->contentPlacementComboBox->currentIndex();
    if (placement == 0) { // grouped
        tempOutputImageWidth = tileWidth * TILES_PER_LINE;
        tempOutputImageHeight = tileHeight * ((amount + (TILES_PER_LINE - 1)) / TILES_PER_LINE);
    } else if (placement == 2) { // tiles on one column
        tempOutputImageWidth = tileWidth;
        tempOutputImageHeight = tileHeight * amount;
    } else { // placement == 1 -- tiles on one line
        tempOutputImageWidth = tileWidth * amount;
        tempOutputImageHeight = tileHeight;
    }

    tempOutputImage = QImage(tempOutputImageWidth, tempOutputImageHeight, QImage::Format_ARGB32);
    tempOutputImage.fill(Qt::transparent);

    QPainter painter(&tempOutputImage);

    if (placement == 0) { // grouped
        unsigned dx = 0, dy = 0;
        for (int i = tileFrom; i <= tileTo; i++) {
            if (progress.wasCanceled()) {
                return false;
            }
            progress.setValue(100 * (i - tileFrom) / amount);

            const QImage image = this->til->getFlatTileImage(i);

            painter.drawImage(dx, dy, image);

            dx += image.width();
            if (dx >= tempOutputImageWidth) {
                dx = 0;
                dy += image.height();
            }
        }
    } else {
        int cursor = 0;
        for (int i = tileFrom; i <= tileTo; i++) {
            if (progress.wasCanceled()) {
                return false;
            }
            progress.setValue(100 * (i - tileFrom) / amount);

            const QImage image = this->til->getFlatTileImage(i);
            if (placement == 2) { // tiles on one column
                painter.drawImage(0, cursor, image);
                cursor += image.height();
            } else { // placement == 1 -- tiles on one line
                painter.drawImage(cursor, 0, image);
                cursor += image.width();
            }
        }
    }

    painter.end();

    this->saveImage(tempOutputImage, outputFilePath);
    return true;
}

bool ExportDialog::exportLevelSubtiles(QProgressDialog &progress)
{
    QString fileName = QFileInfo(this->min->getFilePath()).fileName();

    progress.setLabelText("Exporting " + fileName + " level subtiles...");

    QString outputFilePathBase = ui->outputFolderEdit->text() + "/" + fileName.replace(".", "_");

    int count = this->min->getSubtileCount();
    int subtileFrom = this->ui->contentRangeFromEdit->text().toUInt();
    if (subtileFrom != 0) {
        subtileFrom--;
    }
    int subtileTo = this->ui->contentRangeToEdit->text().toUInt();
    if (subtileTo == 0 || subtileTo > count) {
        subtileTo = count;
    }
    subtileTo--;
    int amount = subtileTo - subtileFrom + 1;
    // nothing to export
    if (amount <= 0) {
        return true;
    }
    // single subtile
    if (amount == 1 && subtileFrom == 0) {
        // one file for the only subtile (not indexed)
        QString outputFilePath = outputFilePathBase + this->getFileFormatExtension();
        this->saveImage(this->min->getSubtileImage(0), outputFilePath);
        return true;
    }
    // multiple subtiles
    if (amount == 1 || this->ui->filesCountComboBox->currentIndex() != 0) {
        // one file for each subtile (indexed)
        for (int i = subtileFrom; i <= subtileTo; i++) {
            if (progress.wasCanceled()) {
                return false;
            }

            progress.setValue(100 * (i - subtileFrom) / amount);

            QString outputFilePath = outputFilePathBase + "_subtile"
                + QString("%1").arg(i, 4, 10, QChar('0')) + this->getFileFormatExtension();

            this->saveImage(this->min->getSubtileImage(i), outputFilePath);
        }
        return true;
    }
    // one file for all subtiles
    if (subtileFrom != 0 || subtileTo < count - 1) {
        outputFilePathBase += QString::number(subtileFrom + 1) + "_" + QString::number(subtileTo + 1);
    }
    QString outputFilePath = outputFilePathBase + this->getFileFormatExtension();

    unsigned subtileWidth = this->min->getSubtileWidth() * MICRO_WIDTH;
    unsigned subtileHeight = this->min->getSubtileHeight() * MICRO_HEIGHT;

    QImage tempOutputImage;
    unsigned tempOutputImageWidth = 0;
    unsigned tempOutputImageHeight = 0;
    int placement = this->ui->contentPlacementComboBox->currentIndex();
    if (placement == 0) { // grouped
        tempOutputImageWidth = subtileWidth * EXPORT_SUBTILES_PER_LINE;
        tempOutputImageHeight = subtileHeight * ((amount + (EXPORT_SUBTILES_PER_LINE - 1)) / EXPORT_SUBTILES_PER_LINE);
    } else if (placement == 2) { // subtiles on one column
        tempOutputImageWidth = subtileWidth;
        tempOutputImageHeight = subtileHeight * amount;
    } else { // placement == 1 -- subtiles on one line
        tempOutputImageWidth = subtileWidth * amount;
        tempOutputImageHeight = subtileHeight;
        if ((amount % (TILE_WIDTH * TILE_HEIGHT)) == 0) {
            tempOutputImageWidth += subtileWidth; // add an extra subtile to ensure it is not recognized as a flat tile
        }
    }

    tempOutputImage = QImage(tempOutputImageWidth, tempOutputImageHeight, QImage::Format_ARGB32);
    tempOutputImage.fill(Qt::transparent);

    QPainter painter(&tempOutputImage);

    if (placement == 0) { // grouped
        unsigned dx = 0, dy = 0;
        for (int i = subtileFrom; i <= subtileTo; i++) {
            if (progress.wasCanceled()) {
                return false;
            }
            progress.setValue(100 * (i - subtileFrom) / amount);

            const QImage image = this->min->getSubtileImage(i);

            painter.drawImage(dx, dy, image);

            dx += image.width();
            if (dx >= tempOutputImageWidth) {
                dx = 0;
                dy += image.height();
            }
        }
    } else {
        int cursor = 0;
        for (int i = subtileFrom; i <= subtileTo; i++) {
            if (progress.wasCanceled()) {
                return false;
            }
            progress.setValue(100 * (i - subtileFrom) / amount);

            const QImage image = this->min->getSubtileImage(i);
            if (placement == 2) { // subtiles on one column
                painter.drawImage(0, cursor, image);
                cursor += image.height();
            } else { // placement == 1 -- subtiles on one line
                painter.drawImage(cursor, 0, image);
                cursor += image.width();
            }
        }
    }

    painter.end();

    this->saveImage(tempOutputImage, outputFilePath);
    return true;
}

bool ExportDialog::exportFrames(QProgressDialog &progress)
{
    QString fileName = QFileInfo(this->gfx->getFilePath()).fileName();

    progress.setLabelText("Exporting " + fileName + " frames...");

    QString outputFilePathBase = ui->outputFolderEdit->text() + "/" + fileName.replace(".", "_");

    int count = this->gfx->getFrameCount();
    int frameFrom = this->ui->contentRangeFromEdit->text().toUInt();
    if (frameFrom != 0) {
        frameFrom--;
    }
    int frameTo = this->ui->contentRangeToEdit->text().toUInt();
    if (frameTo == 0 || frameTo > count) {
        frameTo = count;
    }
    frameTo--;
    int amount = frameTo - frameFrom + 1;
    // nothing to export
    if (amount <= 0) {
        return true;
    }
    // single frame
    if (amount == 1 && frameFrom == 0) {
        // one file for the only frame (not indexed)
        QString outputFilePath = outputFilePathBase + this->getFileFormatExtension();
        this->saveImage(this->getFrameImage(0), outputFilePath);
        return true;
    }
    int placement = this->ui->contentPlacementComboBox->currentIndex();
    // multiple frames
    if (placement == EXPORT_PLACEMENT_ANIMATED && this->ui->filesCountComboBox->currentIndex() != 0) {
        // one animation for each group (indexed)
        for (int i = 0; i < this->gfx->getGroupCount(); i++) {
            QPair<quint16, quint16> groupFrames = this->gfx->getGroupFrameIndices(i);
            int groupFrom = std::max<int>(groupFrames.first, frameFrom);
            int groupTo = std::min<int>(groupFrames.second, frameTo);
            if (groupFrom > groupTo) {
                continue;
            }

            QString outputFilePath = outputFilePathBase + "_group"
                + QString("%1").arg(i, 4, 10, QChar('0')) + this->getFileFormatExtension();

            if (!this->exportFramesAnimation(groupFrom, groupTo, outputFilePath, progress, frameFrom, amount)) {
                return false;
            }
        }
        return true;
    }
    if (amount == 1 || this->ui->filesCountComboBox->currentIndex() != 0) {
        // one file for each frame (indexed)
        for (int i = frameFrom; i <= frameTo; i++) {
            if (progress.wasCanceled()) {
                return false;
            }

            progress.setValue(100 * (i - frameFrom) / amount);

            QString outputFilePath = outputFilePathBase + "_frame"
                + QString("%1").arg(i, 4, 10, QChar('0')) + this->getFileFormatExtension();

            this->saveImage(this->getFrameImage(i), outputFilePath);
        }
        return true;
    }
    // one file for all frames
    if (frameFrom != 0 || frameTo < count - 1) {
        outputFilePathBase += QString::number(frameFrom + 1) + "_" + QString::number(frameTo + 1);
    }
    QString outputFilePath = outputFilePathBase + this->getFileFormatExtension();

    if (placement == EXPORT_PLACEMENT_ANIMATED) {
        return this->exportFramesAnimation(frameFrom, frameTo, outputFilePath, progress, frameFrom, amount);
    }

    QImage tempOutputImage;
    int tempOutputImageWidth = 0;
    int tempOutputImageHeight = 0;

    if (placement == 0) { // grouped
        if (this->gfx->isTileset()) {
            // artifical grouping of a tileset
            int groupImageWidth = 0;
            int groupImageHeight = 0;
            for (int i = frameFrom; i <= frameTo; i++) {
                if (((i - frameFrom) % EXPORT_LVLFRAMES_PER_LINE) == 0) {
                    tempOutputImageWidth = std::max(groupImageWidth, tempOutputImageWidth);
                    tempOutputImageHeight += groupImageHeight;
                    groupImageWidth = 0;
                    groupImageHeight = 0;
                }
                groupImageWidth += this->gfx->getFrameWidth(i);
                groupImageHeight = std::max(this->gfx->getFrameHeight(i), groupImageHeight);
            }
            tempOutputImageWidth = std::max(groupImageWidth, tempOutputImageWidth);
            tempOutputImageHeight += groupImageHeight;
        } else {
            for (int i = 0; i < this->gfx->getGroupCount(); i++) {
                int groupImageWidth = 0;
                int groupImageHeight = 0;
                for (unsigned int j = this->gfx->getGroupFrameIndices(i).first;
                     j <= this->gfx->getGroupFrameIndices(i).second; j++) {
                    if (j < (unsigned)frameFrom || j > (unsigned)frameTo) {
                        continue;
                    }
                    groupImageWidth += this->gfx->getFrameWidth(j);
                    groupImageHeight = std::max(this->gfx->getFrameHeight(j), groupImageHeight);
                }
                tempOutputImageWidth = std::max(groupImageWidth, tempOutputImageWidth);
                tempOutputImageHeight += groupImageHeight;
            }
        }
    } else if (placement == 2) { // frames on one column
        for (int i = frameFrom; i <= frameTo; i++) {
            tempOutputImageWidth = std::max(this->gfx->getFrameWidth(i), tempOutputImageWidth);
            tempOutputImageHeight += this->gfx->getFrameHeight(i);
        }
    } else { // placement == 1 -- frames on one line
        for (int i = frameFrom; i <= frameTo; i++) {
            tempOutputImageWidth += this->gfx->getFrameWidth(i);
            tempOutputImageHeight = std::max(this->gfx->getFrameHeight(i), tempOutputImageHeight);
        }
    }
    tempOutputImage = QImage(tempOutputImageWidth, tempOutputImageHeight, QImage::Format_ARGB32);
    tempOutputImage.fill(Qt::transparent);

    QPainter painter(&tempOutputImage);

    if (placement == 0) { // grouped
        if (this->gfx->isTileset()) {
            // artifical grouping of a tileset
            int cursorY = 0;
            int cursorX = 0;
            int groupImageHeight = 0;
            for (int i = frameFrom; i <= frameTo; i++) {
                if (progress.wasCanceled()) {
                    return false;
                }
                progress.setValue(100 * (i - frameFrom) / amount);

                if (((i - frameFrom) % EXPORT_LVLFRAMES_PER_LINE) == 0) {
                    cursorY += groupImageHeight;
                    cursorX = 0;
                    groupImageHeight = 0;
                }

                const QImage image = this->gfx->getFrameImage(i);
                painter.drawImage(cursorX, cursorY, image);

                cursorX += image.width();
                groupImageHeight = std::max(image.height(), groupImageHeight);
            }
        } else {
            int cursorY = 0;
            for (int i = 0; i < this->gfx->getGroupCount(); i++) {
                int cursorX = 0;
                int groupImageHeight = 0;
                for (unsigned int j = this->gfx->getGroupFrameIndices(i).first;
                     j <= this->gfx->getGroupFrameIndices(i).second; j++) {
                    if (j < (unsigned)frameFrom || j > (unsigned)frameTo) {
                        continue;
                    }
                    if (progress.wasCanceled()) {
                        return false;
                    }
                    progress.setValue(100 * (j - frameFrom) / amount);

                    const QImage image = this->gfx->getFrameImage(j);
                    painter.drawImage(cursorX, cursorY, image);
                    cursorX += image.width();
                    groupImageHeight = std::max(image.height(), groupImageHeight);
                }
                cursorY += groupImageHeight;
            }
        }
    } else {
        int cursor = 0;
        for (int i = frameFrom; i <= frameTo; i++) {
            if (progress.wasCanceled()) {
                return false;
            }
            progress.setValue(100 * (i - frameFrom) / amount);

            const QImage image = this->gfx->getFrameImage(i);
            if (placement == 2) { // frames on one column
                painter.drawImage(0, cursor, image);
                cursor += image.height();
            } else { // placement == 1 -- frames on one line
                painter.drawImage(cursor, 0, image);
                cursor += image.width();
            }
        }
    }

    painter.end();

    this->saveImage(tempOutputImage, outputFilePath);
    return true;
}

void ExportDialog::on_exportButton_clicked()
{
    if (ui->outputFolderEdit->text() == "") {
        QMessageBox::warning(this, "Warning", "Output folder is missing, please choose an output folder.");
        return;
    }

    if (this->gfx == nullptr) {
        QMessageBox::critical(this, "Warning", "No graphics loaded.");
        return;
    }

    bool result;
    this->warnings.clear();
    try {
        // Displaying the progress dialog box
        QProgressDialog progress("Exporting...", "Cancel", 0, 100, this);
        progress.setWindowModality(Qt::WindowModal);
        progress.setMinimumDuration(0);
        progress.setWindowTitle("Export");
        progress.setLabelText("Exporting");
        progress.setValue(0);
        progress.show();

        switch (this->ui->contentTypeComboBox->currentIndex()) {
        case 0:
            result = this->exportFrames(progress);
            break;
        case 1:
            result = this->exportLevelSubtiles(progress);
            break;
        case 2:
            result = this->exportLevelTiles(progress);
            break;
        default: // case EXPORT_TYPE_TILES_25D:
            result = this->exportLevelTiles25D(progress);
            break;
        }
    } catch (const Convert::Error &e) {
        QMessageBox::critical(this, "Error", e.message());
        return;
    } catch (...) {
        QMessageBox::critical(this, "Error", "Export Failed.");
        return;
    }
    if (result && !this->warnings.isEmpty()) {
        QMessageBox::warning(this, "Warning", "Export successful, but:\n\n" + this->warnings.join("\n"));
        this->close();
    } else if (result) {
        QMessageBox::information(this, "Information", "Export successful.");
        this->close();
    } else {
        QMessageBox::warning(this, "Export Canceled", "Export was canceled.");
    }
}

void ExportDialog::on_exportCancelButton_clicked()
{
    this->close();
}
