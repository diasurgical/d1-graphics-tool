#include "importdialog.h"

#include <QColorDialog>
#include <QFileDialog>
#include <QMessageBox>

#include "mainwindow.h"
#include "ui_importdialog.h"

ImportDialog::ImportDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ImportDialog())
{
    ui->setupUi(this);

    // in the order of IMPORT_TYPE
    ui->typeComboBox->addItem("Font");
    ui->typeComboBox->addItem("Sprite Sheet");
    ui->typeComboBox->addItem("Tileset Sheet");
    ui->typeComboBox->setItemData(static_cast<int>(IMPORT_TYPE::SpriteSheet), "Frames of equal size, one row per group (like the grouped frame export)", Qt::ToolTipRole);
    ui->typeComboBox->setItemData(static_cast<int>(IMPORT_TYPE::TilesetSheet), "Flat megatiles, four tiles side by side (like the Flat MegaTile export)", Qt::ToolTipRole);
}

ImportDialog::~ImportDialog()
{
    delete ui;
}

void ImportDialog::initialize(IMPORT_TYPE type)
{
    if (this->type() != type) {
        // the file of another type does not apply
        this->ui->inputFileEdit->clear();
    }
    this->ui->typeComboBox->setCurrentIndex(static_cast<int>(type));
    this->on_typeComboBox_currentIndexChanged(static_cast<int>(type));

    setRenderColor(this->renderColor);
}

IMPORT_TYPE ImportDialog::type() const
{
    return static_cast<IMPORT_TYPE>(this->ui->typeComboBox->currentIndex());
}

void ImportDialog::on_typeComboBox_currentIndexChanged(int index)
{
    (void)index;
    const IMPORT_TYPE type = this->type();
    const bool isSpriteSheet = type == IMPORT_TYPE::SpriteSheet;
    const bool isTilesetSheet = type == IMPORT_TYPE::TilesetSheet;

    this->ui->fontRenderGroupBox->setVisible(type == IMPORT_TYPE::Font);
    this->ui->sheetGroupBox->setVisible(isSpriteSheet || isTilesetSheet);
    for (QWidget *widget : { static_cast<QWidget *>(this->ui->framesLabel), static_cast<QWidget *>(this->ui->framesSpinBox),
             static_cast<QWidget *>(this->ui->groupsLabel), static_cast<QWidget *>(this->ui->groupsSpinBox),
             static_cast<QWidget *>(this->ui->columnsLabel), static_cast<QWidget *>(this->ui->columnsSpinBox) }) {
        widget->setVisible(isSpriteSheet);
    }
    for (QWidget *widget : { static_cast<QWidget *>(this->ui->tilesLabel), static_cast<QWidget *>(this->ui->tilesSpinBox),
             static_cast<QWidget *>(this->ui->subtileHeightLabel), static_cast<QWidget *>(this->ui->subtileHeightSpinBox) }) {
        widget->setVisible(isTilesetSheet);
    }

    this->setWindowTitle("Import " + this->ui->typeComboBox->currentText());
    this->adjustSize();
}

void ImportDialog::setRenderColor(QColor color)
{
    QString red = QString::number(color.red());
    QString green = QString::number(color.green());
    QString blue = QString::number(color.blue());
    QString styleSheet = QString("background: rgb(") + red + QString(",") + green + QString(",") + blue + QString(")");
    ui->fontColorButton->setStyleSheet(styleSheet);
    this->renderColor = color;
}

void ImportDialog::on_inputFileBrowseButton_clicked()
{
    QString selectedFile;
    if (this->type() == IMPORT_TYPE::Font) {
        selectedFile = QFileDialog::getOpenFileName(this, "Select Font File", QString(), "Fonts (*.ttf *.otf)");
    } else {
        selectedFile = QFileDialog::getOpenFileName(this, "Select Sheet", this->ui->inputFileEdit->text(), MainWindow::imageNameFilter());
    }

    if (selectedFile.isEmpty())
        return;

    ui->inputFileEdit->setText(selectedFile);
}

void ImportDialog::on_fontSymbolsEdit_textChanged(const QString &text)
{
    bool ok = false;
    uint test = text.toUInt(&ok, 16);
    if (!ok) {
        ui->fontSymbolsRangeLabel->setText("Error");
        return;
    }

    QString pad = text.toLower();
    while (pad.size() < 2)
        pad = "0" + pad;

    QString start = "U+" + pad + "00";
    QString end = "U+" + pad + "ff";
    ui->fontSymbolsRangeLabel->setText(start + " - " + end);
}

void ImportDialog::on_fontColorButton_clicked()
{
    QColor color = QColorDialog::getColor(this->renderColor);

    if (color.isValid())
        setRenderColor(color);
}

void ImportDialog::on_paletteBrowseButton_clicked()
{
    QString path = QFileDialog::getOpenFileName(this, "Select Palette", this->ui->paletteEdit->text(), "PAL Files (*.pal *.PAL);;All Files (*)");
    if (!path.isEmpty()) {
        this->ui->paletteEdit->setText(path);
    }
}

void ImportDialog::on_importButton_clicked()
{
    if (ui->inputFileEdit->text() == "") {
        QMessageBox::warning(this, "Warning", "Input file is missing, please choose an input file.");
        return;
    }

    MainWindow *mainWindow = dynamic_cast<MainWindow *>(this->parent());
    if (mainWindow == nullptr) {
        QMessageBox::critical(this, "Error", "Window not found.");
        return;
    }

    QString filePath = ui->inputFileEdit->text();
    const QString palettePath = ui->paletteEdit->text().trimmed();
    bool imported = false;
    try {
        switch (this->type()) {
        case IMPORT_TYPE::Font: {
            int pointSize = ui->fontSizeEdit->text().toInt();
            uint symbolPrefix = ui->fontSymbolsEdit->text().toUInt(nullptr, 16) << 8;
            mainWindow->openFontFile(filePath, this->renderColor, pointSize, symbolPrefix);
            imported = true;
        } break;
        case IMPORT_TYPE::SpriteSheet:
            imported = mainWindow->importSpriteSheet(filePath, ui->framesSpinBox->value(), ui->groupsSpinBox->value(), ui->columnsSpinBox->value(), palettePath);
            break;
        case IMPORT_TYPE::TilesetSheet:
            imported = mainWindow->importTilesetSheet(filePath, ui->tilesSpinBox->value(), ui->subtileHeightSpinBox->value(), palettePath);
            break;
        }
    } catch (...) {
        QMessageBox::critical(this, "Error", "Import Failed.");
        return;
    }

    if (imported) {
        this->close();
    }
}

void ImportDialog::on_importCancelButton_clicked()
{
    this->close();
}
