#pragma once

#include <QDialog>

namespace Ui {
class ImportDialog;
}

// what the import dialog makes a new graphic of, in the order of its type combobox
enum class IMPORT_TYPE {
    Font,
    SpriteSheet,
    TilesetSheet,
};

class ImportDialog : public QDialog {
    Q_OBJECT

public:
    explicit ImportDialog(QWidget *parent = nullptr);
    ~ImportDialog();

    void initialize(IMPORT_TYPE type);

private slots:
    void on_typeComboBox_currentIndexChanged(int index);
    void on_inputFileBrowseButton_clicked();
    void on_fontSymbolsEdit_textChanged(const QString &text);
    void on_fontColorButton_clicked();
    void on_paletteBrowseButton_clicked();
    void on_importButton_clicked();
    void on_importCancelButton_clicked();

private:
    IMPORT_TYPE type() const;
    void setRenderColor(QColor color);

    Ui::ImportDialog *ui;
    QColor renderColor = QColor::fromRgb(204, 183, 117);
};
