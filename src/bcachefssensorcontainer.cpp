module;

#include <ksysguard/systemstats/SensorContainer.h>
#include <ksysguard/systemstats/SensorPlugin.h>

#include <QByteArray>
#include <QFile>
#include <QHash>
#include <QSet>
#include <QString>

#include <KLocalizedString>

#include <cstdint>
#include <fcntl.h>

export module BcachefsSensorContainer;

import DeviceSensorObject;
import DeviceUsage;
import FsUsage;
import MountTable;
import ScopedFd;
import VolumeSensorObject;

using namespace KSysGuard;

export struct DeviceSensors {
    uint64_t index = 0;
    DeviceSensorObject* object = nullptr;
};

export struct VolumeSensors {
    QString mountpoint;
    VolumeSensorObject* object = nullptr;
    QHash<uint64_t, DeviceSensors> devices;
};

export class BcachefsSensorContainer : public SensorContainer {
  public:
    explicit BcachefsSensorContainer(SensorPlugin* parent)
        : SensorContainer(QStringLiteral("bcachefs"), i18n("Bcachefs"),
                          parent) {}

    void refresh();

  private:
    void removeVolume(VolumeSensors& volume);

    QHash<QString, VolumeSensors> m_volumes;
};

void BcachefsSensorContainer::removeVolume(VolumeSensors& volume) {
    for (DeviceSensors& device : volume.devices) {
        removeObject(device.object);
        delete device.object;
    }
    removeObject(volume.object);
    delete volume.object;
}

void BcachefsSensorContainer::refresh() {
    const MountTable mounts;
    if (!mounts.valid)
        return;

    QSet<QString> activeMounts;
    for (const QString& mountpoint : mounts.values()) {
        activeMounts.insert(mountpoint);

        auto volumeIt = m_volumes.find(mountpoint);
        if (volumeIt == m_volumes.end()) {
            VolumeSensors volume = {mountpoint,
                                    new VolumeSensorObject(mountpoint, this)};
            volumeIt = m_volumes.insert(mountpoint, volume);
        }
        VolumeSensors& volume = *volumeIt;

        const QByteArray path = QFile::encodeName(mountpoint);
        ScopedFd fd(open(path.constData(), O_RDONLY | O_DIRECTORY | O_CLOEXEC));
        if (fd.fd < 0)
            continue;

        FsUsage usage(fd.fd);
        if (usage.error)
            continue;

        volume.object->update(usage);

        QSet<uint64_t> activeDevices;
        for (const DeviceUsage& info : usage.devices) {
            activeDevices.insert(info.index);
            auto deviceIt = volume.devices.find(info.index);
            if (deviceIt == volume.devices.end()) {
                DeviceSensors device = {
                    info.index,
                    new DeviceSensorObject(volume.object->id() +
                                               QStringLiteral("/device_") +
                                               QString::number(info.index),
                                           info.index, this)};
                deviceIt = volume.devices.insert(info.index, device);
            }
            deviceIt.value().object->update(info);
        }

        for (auto it = volume.devices.begin(); it != volume.devices.end();) {
            if (activeDevices.contains(it.key())) {
                ++it;
                continue;
            }
            removeObject(it.value().object);
            delete it.value().object;
            it = volume.devices.erase(it);
        }
    }

    for (auto it = m_volumes.begin(); it != m_volumes.end();) {
        if (activeMounts.contains(it.key())) {
            ++it;
            continue;
        }
        removeVolume(*it);
        it = m_volumes.erase(it);
    }
}
