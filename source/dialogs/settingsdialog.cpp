#include "settingsdialog.h"

#include <QColorDialog>
#include <QFileDialog>

#include "config/config.h"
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

    this->ui->monsterDataPathLineEdit->setText(Config::value("MonsterDataPath").toString());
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

    // MonsterDataPath
    Config::insert("MonsterDataPath", this->ui->monsterDataPathLineEdit->text().trimmed());

    Config::storeConfiguration();

    emit this->configurationSaved();

    this->close();
}

void SettingsDialog::on_settingsCancelButton_clicked()
{
    this->close();
}
