#include "mpqmanagerdialog.h"

#include <algorithm>

#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include "mpq/gamefiles.h"

namespace {

bool samePath(const QString &a, const QString &b)
{
    return QFileInfo(a) == QFileInfo(b);
}

// The MPQ named name next to path, empty if there is none
QString siblingMpq(const QString &path, const QString &name)
{
    const QFileInfoList entries = QFileInfo(path).dir().entryInfoList(QDir::Files);
    for (const QFileInfo &entry : entries) {
        if (entry.fileName().compare(name, Qt::CaseInsensitive) == 0) {
            return entry.filePath();
        }
    }
    return QString();
}

} // namespace

MpqManagerDialog::MpqManagerDialog(QWidget *parent)
    : QDialog(parent)
{
    this->setWindowTitle("Manage MPQs");
    this->resize(520, 320);

    auto *layout = new QVBoxLayout(this);
    auto *label = new QLabel("The files of the MPQs at the top are used over the ones below, as in the game: a mod over hellfire.mpq over DIABDAT.MPQ. "
                             "A mod can also be a folder.");
    label->setWordWrap(true);
    layout->addWidget(label);

    auto *listLayout = new QHBoxLayout();
    this->list = new QListWidget();
    listLayout->addWidget(this->list);
    auto *buttonsLayout = new QVBoxLayout();
    auto *addMpqButton = new QPushButton("Add MPQ...");
    auto *addFolderButton = new QPushButton("Add Folder...");
    this->moveUpButton = new QPushButton("Move Up");
    this->moveDownButton = new QPushButton("Move Down");
    this->closeButton = new QPushButton("Close MPQ");
    for (QPushButton *button : { addMpqButton, addFolderButton, this->moveUpButton, this->moveDownButton, this->closeButton }) {
        buttonsLayout->addWidget(button);
    }
    buttonsLayout->addStretch();
    listLayout->addLayout(buttonsLayout);
    layout->addLayout(listLayout);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    layout->addWidget(buttons);

    QObject::connect(addMpqButton, &QPushButton::clicked, this, &MpqManagerDialog::addMpqs);
    QObject::connect(addFolderButton, &QPushButton::clicked, this, &MpqManagerDialog::addFolder);
    QObject::connect(this->moveUpButton, &QPushButton::clicked, this, [this]() { this->moveSelected(-1); });
    QObject::connect(this->moveDownButton, &QPushButton::clicked, this, [this]() { this->moveSelected(1); });
    QObject::connect(this->closeButton, &QPushButton::clicked, this, &MpqManagerDialog::closeSelected);
    QObject::connect(this->list, &QListWidget::currentRowChanged, this, &MpqManagerDialog::updateButtons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, this, &MpqManagerDialog::close);
    this->updateButtons();
}

void MpqManagerDialog::setSources(const QStringList &sources)
{
    this->paths = sources;
    this->updateList(this->list->currentRow());
}

void MpqManagerDialog::addSources(const QStringList &sources)
{
    // Diablo and Hellfire are used together
    QStringList added;
    for (const QString &source : sources) {
        added.append(source);
        const QString name = QFileInfo(source).fileName().toLower();
        const QString other = name == "diabdat.mpq" ? siblingMpq(source, "hellfire.mpq") : name == "hellfire.mpq" ? siblingMpq(source, "diabdat.mpq")
                                                                                                                  : QString();
        if (!other.isEmpty()) {
            added.append(other);
        }
    }

    int lastRow = -1;
    for (const QString &source : added) {
        const auto existing = std::find_if(this->paths.begin(), this->paths.end(), [&source](const QString &path) { return samePath(path, source); });
        if (existing != this->paths.end()) {
            lastRow = static_cast<int>(existing - this->paths.begin());
            continue;
        }
        // over the sources the game loads before it
        const int order = GameFiles::loadOrder(source);
        int row = 0;
        while (row < this->paths.count() && GameFiles::loadOrder(this->paths[row]) > order) {
            row++;
        }
        this->paths.insert(row, QDir::fromNativeSeparators(source));
        lastRow = row;
    }
    this->updateList(lastRow);
    emit this->sourcesChanged(this->paths);
}

void MpqManagerDialog::addMpqs()
{
    QString dir = this->paths.isEmpty() ? QString() : QFileInfo(this->paths.last()).absolutePath();
    const QStringList files = QFileDialog::getOpenFileNames(this, "Add MPQ", dir, "MPQ Files (*.mpq *.MPQ)");
    if (!files.isEmpty()) {
        this->addSources(files);
    }
}

void MpqManagerDialog::addFolder()
{
    const QString folder = QFileDialog::getExistingDirectory(this, "Add Folder (a mod or an extracted MPQ)", QString(), QFileDialog::ShowDirsOnly);
    if (!folder.isEmpty()) {
        this->addSources({ folder });
    }
}

void MpqManagerDialog::moveSelected(int offset)
{
    const int row = this->list->currentRow();
    const int target = row + offset;
    if (row < 0 || target < 0 || target >= this->paths.count()) {
        return;
    }
    this->paths.move(row, target);
    this->updateList(target);
    emit this->sourcesChanged(this->paths);
}

void MpqManagerDialog::closeSelected()
{
    const int row = this->list->currentRow();
    if (row < 0) {
        return;
    }
    this->paths.removeAt(row);
    this->updateList(std::min(row, static_cast<int>(this->paths.count()) - 1));
    emit this->sourcesChanged(this->paths);
}

void MpqManagerDialog::updateList(int selectedRow)
{
    this->list->clear();
    for (const QString &path : this->paths) {
        auto *item = new QListWidgetItem(QDir::toNativeSeparators(path));
        if (!QFileInfo::exists(path)) {
            item->setToolTip("Not found");
            item->setForeground(Qt::gray);
        }
        this->list->addItem(item);
    }
    if (selectedRow >= 0 && selectedRow < this->list->count()) {
        this->list->setCurrentRow(selectedRow);
    }
    this->updateButtons();
}

void MpqManagerDialog::updateButtons()
{
    const int row = this->list->currentRow();
    this->moveUpButton->setEnabled(row > 0);
    this->moveDownButton->setEnabled(row >= 0 && row + 1 < this->list->count());
    this->closeButton->setEnabled(row >= 0);
}
