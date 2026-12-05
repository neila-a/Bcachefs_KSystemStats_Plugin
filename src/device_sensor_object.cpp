module;

#include <ksysguard/formatter/Unit.h>
#include <ksysguard/systemstats/SensorContainer.h>
#include <ksysguard/systemstats/SensorObject.h>
#include <ksysguard/systemstats/SensorProperty.h>

#include <QHash>
#include <QString>
#include <QVariant>

#include <cstdint>

export module DeviceSensorObject;

import DeviceUsage;
import SensorPropertyHelpers;

using namespace KSysGuard;

export class DeviceSensorObject : public SensorObject {
  public:
    DeviceSensorObject(const QString& id, uint64_t index,
                       SensorContainer* parent);

    void update(const DeviceUsage& info);

  private:
    SensorProperty* const m_dev = nullptr;
    SensorProperty* m_usePercent = nullptr;
    QHash<QString, SensorProperty*> m_fields;
};

DeviceSensorObject::DeviceSensorObject(const QString& id, uint64_t index,
                                       SensorContainer* parent)
    : SensorObject(id, QStringLiteral("device_") + QString::number(index),
                   parent),
      m_dev(new SensorProperty(QStringLiteral("dev"), QStringLiteral("Device"),
                               this)) {
    QT_WARNING_PUSH
    QT_WARNING_DISABLE_DEPRECATED
    m_dev->setVariantType(static_cast<QVariant::Type>(QMetaType::QString));
    QT_WARNING_POP
    m_usePercent = new SensorProperty(QStringLiteral("used"),
                                      QStringLiteral("Used"), this);
    m_usePercent->setUnit(KSysGuard::UnitPercent);
    m_usePercent->setMax(100.0);

    SensorProperty* capacity = addBytesProperty(
        this, m_fields, QStringLiteral("capacity"), QStringLiteral("Capacity"));

    auto addUsageFields = [&](const QString& id, const QString& name) {
        SensorProperty* data =
            addBytesProperty(this, m_fields, id, name, capacity);
        addPercentageProperty(this, m_fields, id + QStringLiteral("Percent"),
                              name + QStringLiteral(" Percentage"), data);
        const QString fragmentedId = id + QStringLiteral("Fragmented");
        const QString fragmentedName = name + QStringLiteral(" fragmented");
        SensorProperty* fragmented = addBytesProperty(
            this, m_fields, fragmentedId, fragmentedName, capacity);
        addPercentageProperty(
            this, m_fields, fragmentedId + QStringLiteral("Percent"),
            fragmentedName + QStringLiteral(" Percentage"), fragmented);
    };
    addUsageFields(QStringLiteral("free"), QStringLiteral("Free"));
    addUsageFields(QStringLiteral("journal"), QStringLiteral("Journal"));
    addUsageFields(QStringLiteral("btree"), QStringLiteral("B-tree"));
    addUsageFields(QStringLiteral("user"), QStringLiteral("User"));
    addUsageFields(QStringLiteral("cached"), QStringLiteral("Cached"));
    addUsageFields(QStringLiteral("needDiscard"),
                   QStringLiteral("Need discard"));
}

void DeviceSensorObject::update(const DeviceUsage& info) {
    setName(info.label + QStringLiteral(" (device_") +
            QString::number(info.index) + QLatin1Char(')'));
    m_dev->setValue(info.dev);
    setBytes(m_usePercent, info.usePercent);
    setBytes(m_fields.value(QStringLiteral("capacity")), info.capacity);
    setUsage(m_fields, QStringLiteral("free"), info.free);
    setUsage(m_fields, QStringLiteral("journal"), info.journal);
    setUsage(m_fields, QStringLiteral("btree"), info.btree);
    setUsage(m_fields, QStringLiteral("user"), info.user);
    setUsage(m_fields, QStringLiteral("cached"), info.cached);
    setUsage(m_fields, QStringLiteral("needDiscard"), info.needDiscard);
}
