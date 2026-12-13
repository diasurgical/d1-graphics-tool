#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QTreeWidget>

class MpqArchive;

// The graphics of an MPQ archive as a tree of its folders, opening one asks the main window to open it
class MpqDialog : public QDialog {
    Q_OBJECT

public:
    explicit MpqDialog(QWidget *parent = nullptr);

    void setArchive(const MpqArchive *archive);

signals:
    // a file of the archive (e.g. levels/l1data/l1.cel) is to be opened
    void fileActivated(const QString &file);

private:
    void openSelected();
    void applyFilter(const QString &text);
    void updateOpenButton();

    QLineEdit *filterEdit;
    QTreeWidget *tree;
    QPushButton *openButton;
};
