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

class GameData;

// The exports of the Tools menu that work on the graphics of a game folder or MPQ instead of the open file
class BatchExportDialog : public QDialog {
    Q_OBJECT

public:
    enum class Mode {
        // every graphic as images
        AllGraphics,
        // the monster and object tilesets for Tiled
        TiledTilesets,
    };

    explicit BatchExportDialog(QWidget *parent = nullptr);

    // defaultSource is offered if no source is selected yet (e.g. the open MPQ)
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
    void browseOutput();
    void run();
    void exportAll(const QString &folder, const QString &sourceName, const QString &output);
    void exportTiledTilesets(const QString &folder, const QString &sourceName, const QString &output);
    void setRunning(bool running);

    Mode mode = Mode::AllGraphics;
    const GameData *gameData = nullptr;
    bool running = false;
    bool canceled = false;

    QLineEdit *sourceEdit;
    QPushButton *sourceFolderButton;
    QPushButton *sourceMpqButton;
    QLineEdit *outputEdit;
    QPushButton *outputButton;
    QGroupBox *settingsGroupBox;
    QLabel *formatLabel;
    QComboBox *formatComboBox;
    QCheckBox *monstersCheckBox;
    QCheckBox *objectsCheckBox;
    QLabel *statusLabel;
    QProgressBar *progressBar;
    QPlainTextEdit *logEdit;
    QDialogButtonBox *buttons;
    QPushButton *exportButton;
};
