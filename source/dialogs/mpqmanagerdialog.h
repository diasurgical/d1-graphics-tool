#pragma once

#include <QDialog>
#include <QListWidget>
#include <QPushButton>
#include <QStringList>

/**
 * The MPQs whose files the tool uses, the first one over the ones after it, like the game reads a mod over hellfire.mpq
 * over DIABDAT.MPQ. A mod can also be a folder (and the game an extracted MPQ). The files are opened from them with Open
 * from MPQ, and files opened from elsewhere (e.g. the folder of a mod) find their palettes in them.
 */
class MpqManagerDialog : public QDialog {
    Q_OBJECT

public:
    explicit MpqManagerDialog(QWidget *parent = nullptr);

    void setSources(const QStringList &sources);
    const QStringList &sources() const
    {
        return this->paths;
    }
    /**
     * Add MPQs or folders where the game loads them: the mods over Hellfire over Diablo. The DIABDAT.MPQ next to a
     * hellfire.mpq and the other way round are added with it, as the game uses both. Sources already in the list are
     * kept where they are.
     */
    void addSources(const QStringList &sources);

signals:
    // the sources changed, the first one first
    void sourcesChanged(const QStringList &sources);

private:
    void addMpqs();
    void addFolder();
    void moveSelected(int offset);
    void closeSelected();
    void updateList(int selectedRow);
    void updateButtons();

    QStringList paths;
    QListWidget *list;
    QPushButton *moveUpButton;
    QPushButton *moveDownButton;
    QPushButton *closeButton;
};
