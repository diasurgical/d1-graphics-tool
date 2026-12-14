#include "settingsdialog.h"

#include <QColorDialog>
#include <QFileDialog>

#include "config/config.h"
#include "gamedata/gamedata.h"
#include "mpq/mpqpacker.h"
#include "ui_settingsdialog.h"

SettingsDialog::SettingsDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::SettingsDialog)
{
    ui->setupUi(this);
}

SettingsDialog::~SettingsDialog()
{
    delete ui;
}

void SettingsDialog::initialize()
{
    QColor palDefaultColor = QColor(Config::value("PaletteDefaultColor").toString());
    this->ui->defaultPaletteColorLineEdit->setText(palDefaultColor.name());

    QColor palSelectionBorderColor = QColor(Config::value("PaletteSelectionBorderColor").toString());
    this->ui->paletteSelectionBorderColorLineEdit->setText(palSelectionBorderColor.name());

    QColor graphicsBackgroundColor = QColor(Config::value("GraphicsBackgroundColor").toString());
    this->ui->graphicsBackgroundColorLineEdit->setText(graphicsBackgroundColor.name());

    this->ui->graphicsDefaultZoomSpinBox->setValue(Config::value("GraphicsDefaultZoom").toInt(2));
    this->ui->graphicsAutoFitZoomCheckBox->setChecked(Config::value("GraphicsAutoFitZoom").toBool(true));

    // the built-in game data is shown by its item, a JSON file by its path
    QString gameData = Config::value("GameData").toString();
    for (int i = 0; i < this->ui->gameDataComboBox->count(); i++) {
        if (gameData.compare(this->ui->gameDataComboBox->itemText(i), Qt::CaseInsensitive) == 0)
            gameData = this->ui->gameDataComboBox->itemText(i);
    }
    this->ui->gameDataComboBox->setCurrentText(gameData);

    this->ui->monsterDataPathLineEdit->setText(Config::value("MonsterDataPath").toString());

    // the items are in the order of the profiles
    this->ui->mpqPackingComboBox->setCurrentIndex(static_cast<int>(MpqPacker::profileFromName(Config::value("MpqPacking").toString())));
}

void SettingsDialog::on_defaultPaletteColorPushButton_clicked()
{
    QColor color = QColor(ui->defaultPaletteColorLineEdit->text());
    color = QColorDialog::getColor(color);

    if (color.isValid())
        this->ui->defaultPaletteColorLineEdit->setText(color.name());
}

void SettingsDialog::on_paletteSelectionBorderColorPushButton_clicked()
{
    QColor color = QColor(ui->paletteSelectionBorderColorLineEdit->text());
    color = QColorDialog::getColor(color);

    if (color.isValid())
        this->ui->paletteSelectionBorderColorLineEdit->setText(color.name());
}

void SettingsDialog::on_graphicsBackgroundColorPushButton_clicked()
{
    QColor color = QColor(ui->graphicsBackgroundColorLineEdit->text());
    color = QColorDialog::getColor(color);

    if (color.isValid())
        this->ui->graphicsBackgroundColorLineEdit->setText(color.name());
}

void SettingsDialog::on_gameDataPushButton_clicked()
{
    QString path = QFileDialog::getOpenFileName(this, "Select game data", this->ui->gameDataComboBox->currentText(), "JSON Files (*.json *.JSON)");

    if (!path.isEmpty())
        this->ui->gameDataComboBox->setCurrentText(path);
}

void SettingsDialog::on_monsterDataPathPushButton_clicked()
{
    QString dir = QFileDialog::getExistingDirectory(this, "Select monster data folder", this->ui->monsterDataPathLineEdit->text());

    if (!dir.isEmpty())
        this->ui->monsterDataPathLineEdit->setText(dir);
}

void SettingsDialog::on_settingsOkButton_clicked()
{
    // PaletteDefaultColor
    QColor palDefaultColor = QColor(ui->defaultPaletteColorLineEdit->text());
    Config::insert("PaletteDefaultColor", palDefaultColor.name());

    // PaletteSelectionBorderColor
    QColor palSelectionBorderColor = QColor(ui->paletteSelectionBorderColorLineEdit->text());
    Config::insert("PaletteSelectionBorderColor", palSelectionBorderColor.name());

    // GraphicsBackgroundColor
    QColor graphicsBackgroundColor = QColor(ui->graphicsBackgroundColorLineEdit->text());
    Config::insert("GraphicsBackgroundColor", graphicsBackgroundColor.name());

    // GraphicsDefaultZoom
    Config::insert("GraphicsDefaultZoom", this->ui->graphicsDefaultZoomSpinBox->value());

    // GraphicsAutoFitZoom
    Config::insert("GraphicsAutoFitZoom", this->ui->graphicsAutoFitZoomCheckBox->isChecked());

    // GameData, the built-in ones are stored by their name
    QString gameData = this->ui->gameDataComboBox->currentText().trimmed();
    for (const char *builtIn : { GameData::DIABLO, GameData::HELLFIRE }) {
        if (gameData.compare(builtIn, Qt::CaseInsensitive) == 0)
            gameData = builtIn;
    }
    Config::insert("GameData", gameData.isEmpty() ? GameData::DEFAULT : gameData);

    // MonsterDataPath
    Config::insert("MonsterDataPath", this->ui->monsterDataPathLineEdit->text().trimmed());

    // MpqPacking
    const bool compatible = this->ui->mpqPackingComboBox->currentIndex() == static_cast<int>(MpqPacker::Profile::Compatible);
    Config::insert("MpqPacking", compatible ? MpqPacker::COMPATIBLE : MpqPacker::DEVILUTIONX);

    Config::storeConfiguration();

    emit this->configurationSaved();

    this->close();
}

void SettingsDialog::on_settingsCancelButton_clicked()
{
    this->close();
}
