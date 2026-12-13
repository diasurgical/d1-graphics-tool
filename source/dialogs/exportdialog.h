#pragma once

#include <QDialog>
#include <QProgressDialog>

#include "d1formats/d1amp.h"
#include "d1formats/d1gfx.h"
#include "d1formats/d1min.h"
#include "d1formats/d1sol.h"
#include "d1formats/d1til.h"
#include "gamedata/gamedata.h"

namespace Ui {
class ExportDialog;
}

// subtiles per line if the output is groupped, an odd number to ensure it is not recognized as a flat tile
#define EXPORT_SUBTILES_PER_LINE 15

// frames per line if the output of a tileset-frames is groupped, an odd number to ensure it is not recognized as a flat tile or as subtiles
#define EXPORT_LVLFRAMES_PER_LINE 31

// index of the "2.5D MegaTile" entry of the type combobox
#define EXPORT_TYPE_TILES_25D 3

// index of the "Animated" entry of the placement combobox (only available for frames exported as GIF)
#define EXPORT_PLACEMENT_ANIMATED 3

class ExportDialog : public QDialog {
    Q_OBJECT

public:
    explicit ExportDialog(QWidget *parent = nullptr);
    ~ExportDialog();

    void initialize(D1Gfx *gfx, D1Min *min, D1Til *til, D1Sol *sol, D1Amp *amp, const GameData *gameData);

private slots:
    void on_outputFolderBrowseButton_clicked();
    void on_exportButton_clicked();
    void on_exportCancelButton_clicked();
    void on_formatComboBox_currentIndexChanged(int index);
    void on_contentTypeComboBox_currentIndexChanged(int index);
    void on_contentPlacementComboBox_currentIndexChanged(int index);
    void on_specialsCheckBox_toggled(bool checked);
    void on_specialsBrowseButton_clicked();
    void on_specialsMapBrowseButton_clicked();

private:
    QString getFileFormatExtension();
    bool isGifFormat();
    bool isPcxFormat();
    QImage getFrameImage(int frameIndex);
    void updateOptions();
    bool saveImage(const QImage &image, const QString &filePath);
    bool exportFramesAnimation(int frameFrom, int frameTo, const QString &filePath, QProgressDialog &progress, int progressFrom, int progressAmount);

    bool exportLevelTiles25D(QProgressDialog &progress);
    bool exportLevelTiles(QProgressDialog &progress);
    bool exportLevelSubtiles(QProgressDialog &progress);
    bool exportFrames(QProgressDialog &progress);

    Ui::ExportDialog *ui;

    D1Gfx *gfx = nullptr;
    D1Min *min = nullptr;
    D1Til *til = nullptr;
    D1Sol *sol = nullptr;
    D1Amp *amp = nullptr;
    const GameData *gameData = nullptr;
    // the tileset the special frames were selected for
    QString specialsTilesetPath;
    // problems of an export that succeeded, shown with the result
    QStringList warnings;

    QString outputFolder;
};
