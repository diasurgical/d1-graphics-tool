#include "mpqdialog.h"

#include <QDialogButtonBox>
#include <QFileInfo>
#include <QHash>
#include <QHeaderView>
#include <QVBoxLayout>

#include "mpq/mpqarchive.h"

namespace {

// the path of a file in the archive, empty for a folder
constexpr int FILE_ROLE = Qt::UserRole;

bool isGraphicsFile(const QString &file)
{
    const QString suffix = QFileInfo(file).suffix().toLower();
    return suffix == "cel" || suffix == "cl2" || suffix == "clx" || suffix == "pcx";
}

// Show the items that contain the text and the folders with such items, returns whether any of them is shown
bool filterItem(QTreeWidgetItem *item, const QString &text)
{
    if (item->childCount() == 0) {
        const bool visible = text.isEmpty() || item->data(0, FILE_ROLE).toString().contains(text, Qt::CaseInsensitive);
        item->setHidden(!visible);
        return visible;
    }
    bool anyVisible = false;
    for (int i = 0; i < item->childCount(); i++) {
        anyVisible |= filterItem(item->child(i), text);
    }
    item->setHidden(!anyVisible);
    return anyVisible;
}

} // namespace

MpqDialog::MpqDialog(QWidget *parent)
    : QDialog(parent)
{
    this->resize(420, 560);

    auto *layout = new QVBoxLayout(this);
    this->filterEdit = new QLineEdit();
    this->filterEdit->setPlaceholderText("Filter");
    this->filterEdit->setClearButtonEnabled(true);
    layout->addWidget(this->filterEdit);

    this->tree = new QTreeWidget();
    this->tree->setHeaderHidden(true);
    this->tree->setUniformRowHeights(true);
    layout->addWidget(this->tree);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    this->openButton = buttons->addButton("Open", QDialogButtonBox::AcceptRole);
    // Enter opens the selected file through the tree, not through a default button as well
    for (QAbstractButton *button : buttons->buttons()) {
        static_cast<QPushButton *>(button)->setAutoDefault(false);
    }
    layout->addWidget(buttons);

    QObject::connect(this->filterEdit, &QLineEdit::textChanged, this, &MpqDialog::applyFilter);
    QObject::connect(this->tree, &QTreeWidget::itemActivated, this, &MpqDialog::openSelected);
    QObject::connect(this->tree, &QTreeWidget::itemSelectionChanged, this, &MpqDialog::updateOpenButton);
    // the dialog stays open, so more files can be opened from it
    QObject::connect(buttons, &QDialogButtonBox::accepted, this, &MpqDialog::openSelected);
    QObject::connect(buttons, &QDialogButtonBox::rejected, this, &MpqDialog::close);
}

void MpqDialog::setArchive(const MpqArchive *archive)
{
    this->setWindowTitle(QFileInfo(archive->filePath()).fileName());
    this->filterEdit->clear();
    this->tree->clear();

    QHash<QString, QTreeWidgetItem *> folders;
    for (const QString &file : archive->files()) {
        if (!isGraphicsFile(file)) {
            continue;
        }
        QTreeWidgetItem *parent = nullptr;
        const QStringList parts = file.split('/');
        QString folder;
        for (int i = 0; i < parts.count() - 1; i++) {
            folder += parts[i].toLower() + "/";
            QTreeWidgetItem *&item = folders[folder];
            if (item == nullptr) {
                item = parent != nullptr ? new QTreeWidgetItem(parent) : new QTreeWidgetItem(this->tree);
                item->setText(0, parts[i]);
            }
            parent = item;
        }
        QTreeWidgetItem *item = parent != nullptr ? new QTreeWidgetItem(parent) : new QTreeWidgetItem(this->tree);
        item->setText(0, parts.last());
        item->setData(0, FILE_ROLE, file);
    }
    this->updateOpenButton();
}

void MpqDialog::openSelected()
{
    const QList<QTreeWidgetItem *> selected = this->tree->selectedItems();
    if (selected.isEmpty()) {
        return;
    }
    const QString file = selected[0]->data(0, FILE_ROLE).toString();
    if (!file.isEmpty()) {
        emit this->fileActivated(file);
    }
}

void MpqDialog::applyFilter(const QString &text)
{
    for (int i = 0; i < this->tree->topLevelItemCount(); i++) {
        filterItem(this->tree->topLevelItem(i), text.trimmed());
    }
    if (text.trimmed().isEmpty()) {
        this->tree->collapseAll();
    } else {
        this->tree->expandAll();
    }
}

void MpqDialog::updateOpenButton()
{
    const QList<QTreeWidgetItem *> selected = this->tree->selectedItems();
    this->openButton->setEnabled(!selected.isEmpty() && !selected[0]->data(0, FILE_ROLE).toString().isEmpty());
}
