#include <ksysguard/formatter/Unit.h>
#include <ksysguard/systemstats/AggregateSensor.h>
#include <ksysguard/systemstats/SensorContainer.h>
#include <ksysguard/systemstats/SensorObject.h>
#include <ksysguard/systemstats/SensorPlugin.h>
#include <ksysguard/systemstats/SensorProperty.h>

#include <KPluginFactory>

#include <QByteArray>
#include <QFile>
#include <QHash>
#include <QSet>
#include <QString>
#include <QVariant>

#include <fcntl.h>

import DeviceUsage;
import FsUsage;
import MountTable;
import ScopedFd;
import UsageType;

using namespace KSysGuard;

struct DeviceSensors {
    uint64_t index = 0;
    SensorObject* object = nullptr;
    SensorProperty* dev = nullptr;
    SensorProperty* usePercent = nullptr;
    QHash<QString, SensorProperty*> fields;
};

struct VolumeSensors {
    QString mountpoint;
    SensorObject* object = nullptr;
    QHash<QString, SensorProperty*> fields;
    QHash<uint64_t, DeviceSensors> devices;
};

static SensorProperty* addBytesProperty(SensorObject* object,
                                        QHash<QString, SensorProperty*>& fields,
                                        const QString& id, const QString& name,
                                        SensorProperty* maxProperty = nullptr) {
    auto* property = new SensorProperty(id, name, object);
    property->setUnit(KSysGuard::UnitByte);
    QT_WARNING_PUSH
    QT_WARNING_DISABLE_DEPRECATED
    property->setVariantType(static_cast<QVariant::Type>(QMetaType::ULongLong));
    QT_WARNING_POP
    property->setShortName(name);
    if (maxProperty)
        property->setMax(maxProperty);
    fields.insert(id, property);
    return property;
}

static void addPercentageProperty(SensorObject* object,
                                  QHash<QString, SensorProperty*>& fields,
                                  const QString& id, const QString& name,
                                  SensorProperty* base) {
    auto* property = new KSysGuard::PercentageSensor(object, id, name);
    property->setShortName(base->info().shortName);
    property->setBaseSensor(base);
    fields.insert(id, property);
}

static void setBytes(SensorProperty* property, uint64_t bytes) {
    property->setValue(QVariant::fromValue(static_cast<qulonglong>(bytes)));
}

static void setUsage(const QHash<QString, SensorProperty*>& fields,
                     const QString& id, const UsageType& usage) {
    setBytes(fields.value(id), usage.data);
    setBytes(fields.value(id + QStringLiteral("Fragmented")), usage.fragmented);
}

static QString mountId(const QString& mountpoint) {
    QString id;
    bool afterSlash = true;
    for (const QChar ch : mountpoint) {
        if (ch == QLatin1Char('/')) {
            afterSlash = true;
            continue;
        }
        if (afterSlash && !id.isEmpty())
            id.append(QLatin1Char('_'));
        afterSlash = false;
        if (ch.isLetterOrNumber() || ch == QLatin1Char('_') ||
            ch == QLatin1Char('-'))
            id.append(ch);
        else
            id.append(QLatin1Char('_'));
    }
    if (id.isEmpty())
        id = QStringLiteral("root");
    return id;
}

class Bcachefs_KSystemStats_Plugin : public SensorPlugin {
    Q_OBJECT
  public:
    explicit Bcachefs_KSystemStats_Plugin(QObject* parent,
                                          const QVariantList& args)
        : SensorPlugin(parent, args) {
        m_container = new SensorContainer(QStringLiteral("bcachefs"),
                                          QStringLiteral("Bcachefs"), this);
        refresh();
    }

    void update() override { refresh(); }

  private:
    void refresh();
    VolumeSensors createVolume(const QString& mountpoint);
    DeviceSensors createDevice(VolumeSensors& volume, uint64_t index);
    void removeVolume(VolumeSensors& volume);

    SensorContainer* m_container = nullptr;
    QHash<QString, VolumeSensors> m_volumes;
};

VolumeSensors
Bcachefs_KSystemStats_Plugin::createVolume(const QString& mountpoint) {
    VolumeSensors volume;
    volume.mountpoint = mountpoint;
    volume.object =
        new SensorObject(mountId(mountpoint), mountpoint, m_container);
    SensorProperty* size =
        addBytesProperty(volume.object, volume.fields, QStringLiteral("size"),
                         QStringLiteral("Size"));
    SensorProperty* used =
        addBytesProperty(volume.object, volume.fields, QStringLiteral("used"),
                         QStringLiteral("Used"), size);
    addPercentageProperty(volume.object, volume.fields,
                          QStringLiteral("usedPercent"),
                          QStringLiteral("Used Percentage"), used);
    SensorProperty* free =
        addBytesProperty(volume.object, volume.fields, QStringLiteral("free"),
                         QStringLiteral("Free"), size);
    addPercentageProperty(volume.object, volume.fields,
                          QStringLiteral("freePercent"),
                          QStringLiteral("Free Percentage"), free);
    SensorProperty* cached =
        addBytesProperty(volume.object, volume.fields, QStringLiteral("cached"),
                         QStringLiteral("Cached"), size);
    addPercentageProperty(volume.object, volume.fields,
                          QStringLiteral("cachedPercent"),
                          QStringLiteral("Cached Percentage"), cached);
    SensorProperty* pending = addBytesProperty(
        volume.object, volume.fields, QStringLiteral("pendingReconcile"),
        QStringLiteral("Pending reconcile"), size);
    addPercentageProperty(
        volume.object, volume.fields, QStringLiteral("pendingReconcilePercent"),
        QStringLiteral("Pending reconcile Percentage"), pending);
    return volume;
}

DeviceSensors Bcachefs_KSystemStats_Plugin::createDevice(VolumeSensors& volume,
                                                         uint64_t index) {
    DeviceSensors device;
    device.index = index;
    const QString id = volume.object->id() + QStringLiteral("_device_") +
                       QString::number(index);
    device.object = new SensorObject(
        id, QStringLiteral("device_") + QString::number(index), m_container);

    device.dev = new SensorProperty(QStringLiteral("dev"),
                                    QStringLiteral("Device"), device.object);
    QT_WARNING_PUSH
    QT_WARNING_DISABLE_DEPRECATED
    device.dev->setVariantType(static_cast<QVariant::Type>(QMetaType::QString));
    QT_WARNING_POP
    device.usePercent = new SensorProperty(
        QStringLiteral("used"), QStringLiteral("Used"), device.object);
    device.usePercent->setUnit(KSysGuard::UnitPercent);
    device.usePercent->setMax(100.0);

    SensorProperty* capacity = addBytesProperty(device.object, device.fields,
                                                QStringLiteral("capacity"),
                                                QStringLiteral("Capacity"));

    auto addUsageFields = [&](const QString& id, const QString& name) {
        SensorProperty* data =
            addBytesProperty(device.object, device.fields, id, name, capacity);
        addPercentageProperty(device.object, device.fields,
                              id + QStringLiteral("Percent"),
                              name + QStringLiteral(" Percentage"), data);
        const QString fragmentedId = id + QStringLiteral("Fragmented");
        const QString fragmentedName = name + QStringLiteral(" fragmented");
        SensorProperty* fragmented =
            addBytesProperty(device.object, device.fields, fragmentedId,
                             fragmentedName, capacity);
        addPercentageProperty(device.object, device.fields,
                              fragmentedId + QStringLiteral("Percent"),
                              fragmentedName + QStringLiteral(" Percentage"),
                              fragmented);
    };
    addUsageFields(QStringLiteral("free"), QStringLiteral("Free"));
    addUsageFields(QStringLiteral("journal"), QStringLiteral("Journal"));
    addUsageFields(QStringLiteral("btree"), QStringLiteral("B-tree"));
    addUsageFields(QStringLiteral("user"), QStringLiteral("User"));
    addUsageFields(QStringLiteral("cached"), QStringLiteral("Cached"));
    addUsageFields(QStringLiteral("needDiscard"),
                   QStringLiteral("Need discard"));
    return device;
}

void Bcachefs_KSystemStats_Plugin::removeVolume(VolumeSensors& volume) {
    for (DeviceSensors& device : volume.devices) {
        m_container->removeObject(device.object);
        delete device.object;
    }
    m_container->removeObject(volume.object);
    delete volume.object;
}

void Bcachefs_KSystemStats_Plugin::refresh() {
    const MountTable mounts;
    if (!mounts.valid)
        return;

    QSet<QString> activeMounts;
    for (const QString& mountpoint : mounts.values()) {
        activeMounts.insert(mountpoint);

        auto volumeIt = m_volumes.find(mountpoint);
        if (volumeIt == m_volumes.end())
            volumeIt = m_volumes.insert(mountpoint, createVolume(mountpoint));
        VolumeSensors& volume = *volumeIt;

        const QByteArray path = QFile::encodeName(mountpoint);
        ScopedFd fd(open(path.constData(), O_RDONLY | O_DIRECTORY | O_CLOEXEC));
        if (fd.fd < 0)
            continue;

        FsUsage usage(fd.fd);
        if (usage.error)
            continue;

        setBytes(volume.fields.value(QStringLiteral("size")), usage.size);
        setBytes(volume.fields.value(QStringLiteral("used")), usage.used);
        setBytes(volume.fields.value(QStringLiteral("free")), usage.free);
        setBytes(volume.fields.value(QStringLiteral("cached")), usage.cached);
        setBytes(volume.fields.value(QStringLiteral("pendingReconcile")),
                 usage.pendingReconcile);

        QSet<uint64_t> activeDevices;
        for (const DeviceUsage& info : usage.devices) {
            activeDevices.insert(info.index);
            auto deviceIt = volume.devices.find(info.index);
            if (deviceIt == volume.devices.end())
                deviceIt = volume.devices.insert(
                    info.index, createDevice(volume, info.index));
            DeviceSensors& device = *deviceIt;

            device.object->setName(info.label + QStringLiteral(" (device_") +
                                   QString::number(info.index) +
                                   QLatin1Char(')'));
            device.dev->setValue(info.dev);
            setBytes(device.usePercent, info.usePercent);
            setBytes(device.fields.value(QStringLiteral("capacity")),
                     info.capacity);
            setUsage(device.fields, QStringLiteral("free"), info.free);
            setUsage(device.fields, QStringLiteral("journal"), info.journal);
            setUsage(device.fields, QStringLiteral("btree"), info.btree);
            setUsage(device.fields, QStringLiteral("user"), info.user);
            setUsage(device.fields, QStringLiteral("cached"), info.cached);
            setUsage(device.fields, QStringLiteral("needDiscard"),
                     info.needDiscard);
        }

        for (auto it = volume.devices.begin(); it != volume.devices.end();) {
            if (activeDevices.contains(it.key())) {
                ++it;
                continue;
            }
            m_container->removeObject(it.value().object);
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

K_PLUGIN_CLASS_WITH_JSON(Bcachefs_KSystemStats_Plugin, "metadata.json")

#include "bcachefs_ksystemstats_plugin.moc"
