#pragma once

#include "command.h"
#include "views/celview.h"

#include <QObject>

class RemoveFrameCommand : public QObject, public Command {
    Q_OBJECT

public:
    explicit RemoveFrameCommand(int currentFrameIndex, const QImage img);
    ~RemoveFrameCommand() = default;

    void undo() override;
    void redo() override;

signals:
    void removed(int idxToRemove);
    void inserted(int idxToRestore, const QImage imgToRestore);

private:
    QImage imgToRevert;
    int frameIndexToRevert = 0;
};

class ReplaceFrameCommand : public QObject, public Command {
    Q_OBJECT

public:
    explicit ReplaceFrameCommand(int currentFrameIndex, const QImage imgToReplace, const QImage imgToRestore);
    ~ReplaceFrameCommand() = default;

    void undo() override;
    void redo() override;

signals:
    void undoReplaced(int idxToRemove, const QImage imgToRestore);
    void replaced(int idxToReplace, const QImage imgToReplace);

private:
    QImage imgToReplace;
    QImage imgToRestore;
    int frameIndexToReplace = 0;
};

// Replaces every frame at once, e.g. after recoloring or resizing them all
class ReplaceAllFramesCommand : public QObject, public Command {
    Q_OBJECT

public:
    explicit ReplaceAllFramesCommand(QList<D1GfxFrame> newFrames, QList<D1GfxFrame> oldFrames);
    ~ReplaceAllFramesCommand() = default;

    void undo() override;
    void redo() override;

signals:
    void replaced(const QList<D1GfxFrame> &frames);

private:
    QList<D1GfxFrame> newFrames;
    QList<D1GfxFrame> oldFrames;
};

class AddFrameCommand : public QObject, public Command {
    Q_OBJECT

public:
    explicit AddFrameCommand(int index, QImage &image);
    ~AddFrameCommand() = default;

    void undo() override;
    void redo() override;

signals:
    void undoAdded(int index);
    void added(int index, const QImage &image);

private:
    QImage m_image;
    int m_index = 0;
};

class AddGroupCommand : public QObject, public Command {
    Q_OBJECT

public:
    explicit AddGroupCommand(int groupIndex, int frameIndex, QList<QImage> images);
    ~AddGroupCommand() = default;

    void undo() override;
    void redo() override;

signals:
    void undoAdded(int groupIndex);
    void added(int groupIndex, int frameIndex, const QList<QImage> &images);

private:
    QList<QImage> m_images;
    int m_groupIndex = 0;
    int m_frameIndex = 0;
};
