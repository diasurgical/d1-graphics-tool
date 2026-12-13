// Registers D1Pcx as a Qt image format, so QImage, QImageReader and QImageWriter handle PCX files.
// The plugin is linked into the executable and imported in main.cpp with Q_IMPORT_PLUGIN.
#define QT_STATICPLUGIN

#include <QImageIOHandler>
#include <QImageIOPlugin>

#include "d1pcx.h"

class D1PcxHandler : public QImageIOHandler {
public:
    bool canRead() const override
    {
        if (!D1Pcx::canRead(this->device())) {
            return false;
        }
        this->setFormat("pcx");
        return true;
    }

    bool read(QImage *image) override
    {
        return D1Pcx::read(this->device(), *image);
    }

    bool write(const QImage &image) override
    {
        return D1Pcx::write(this->device(), image);
    }
};

class D1PcxPlugin : public QImageIOPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QImageIOHandlerFactoryInterface_iid FILE "d1pcxplugin.json")

public:
    Capabilities capabilities(QIODevice *device, const QByteArray &format) const override
    {
        if (format == "pcx") {
            return CanRead | CanWrite;
        }
        if (!format.isEmpty() || device == nullptr || !device->isOpen()) {
            return {};
        }
        Capabilities capabilities;
        if (device->isReadable() && D1Pcx::canRead(device)) {
            capabilities |= CanRead;
        }
        if (device->isWritable()) {
            capabilities |= CanWrite;
        }
        return capabilities;
    }

    QImageIOHandler *create(QIODevice *device, const QByteArray &format) const override
    {
        auto *handler = new D1PcxHandler();
        handler->setDevice(device);
        handler->setFormat(format);
        return handler;
    }
};

#include "d1pcxplugin.moc"
