#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QTreeWidget>

// The graphics of the loaded MPQs as a tree of their folders, opening one asks the main window to open it
class MpqDialog : public QDialog {
    Q_OBJECT

public:
    explicit MpqDialog(QWidget *parent = nullptr);

    // The files of the MPQs (relative paths, e.g. levels/l1data/l1.cel)
    void setFiles(const QStringList &files);

signals:
    // a file of the MPQs (e.g. levels/l1data/l1.cel) is to be opened
    void fileActivated(const QString &file);

private:
    void openSelected();
    void applyFilter(const QString &text);
    void updateOpenButton();

    QLineEdit *filterEdit;
    QTreeWidget *tree;
    QPushButton *openButton;
};
