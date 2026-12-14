#pragma once

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QWidget>

class GameData;

// The exports of the Tools menu that work on the graphics of a game folder or MPQ instead of the open file
class BatchExportDialog : public QDialog {
    Q_OBJECT

public:
    enum class Mode {
        // every graphic as images
        AllGraphics,
        // the tilesets of the Tiled setup in tiled/
        TiledTilesets,
    };

    explicit BatchExportDialog(QWidget *parent = nullptr);

    // The MPQs of Manage MPQs are offered if no source is selected yet, or else defaultSource
    void initialize(Mode mode, const GameData *gameData, const QString &defaultSource);

    // messages of the running export
    void appendLog(const QString &text);
    // returns false if the export is to be canceled
    bool updateProgress(int done, int total);

protected:
    void reject() override;

private:
    void browseSourceFolder();
    void browseSourceMpq();
    void browseHellfireFolder();
    void browseHellfireMpq();
    void browseModFolder();
    void browseModMpq();
    // offer the HELLFIRE.MPQ next to the DIABDAT.MPQ of the source, if no Hellfire source is selected yet
    void suggestHellfireSource();
    void browseOutput();
    void run();
    void exportAll(const QString &folder, const QString &sourceName, const QString &output);
    void setRunning(bool running);

    Mode mode = Mode::AllGraphics;
    const GameData *gameData = nullptr;
    bool running = false;
    bool canceled = false;

    QLineEdit *sourceEdit;
    QPushButton *sourceFolderButton;
    QPushButton *sourceMpqButton;
    QLabel *hellfireLabel;
    QWidget *hellfireWidget;
    QLineEdit *hellfireEdit;
    QLabel *modLabel;
    QWidget *modWidget;
    QLineEdit *modEdit;
    QLineEdit *outputEdit;
    QPushButton *outputButton;
    QGroupBox *settingsGroupBox;
    QLabel *formatLabel;
    QComboBox *formatComboBox;
    QCheckBox *levelsCheckBox;
    QCheckBox *monstersCheckBox;
    QCheckBox *objectsCheckBox;
    QCheckBox *dunFilesCheckBox;
    QLabel *statusLabel;
    QProgressBar *progressBar;
    QPlainTextEdit *logEdit;
    QDialogButtonBox *buttons;
    QPushButton *exportButton;
};
