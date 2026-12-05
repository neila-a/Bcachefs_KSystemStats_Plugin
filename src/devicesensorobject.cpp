module;

#include <ksysguard/formatter/Unit.h>
#include <ksysguard/systemstats/SensorContainer.h>
#include <ksysguard/systemstats/SensorObject.h>
#include <ksysguard/systemstats/SensorProperty.h>

#include <QHash>
#include <QString>
#include <QVariant>

#include <KLocalizedString>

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
    SensorProperty* const m_usePercent = nullptr;
    QHash<QString, SensorProperty*> m_fields;
};

DeviceSensorObject::DeviceSensorObject(const QString& id, uint64_t index,
                                       SensorContainer* parent)
    : SensorObject(id, QStringLiteral("device_") + QString::number(index),
                   parent),
      m_dev(new SensorProperty(QStringLiteral("dev"), i18n("Device"), this)),
      m_usePercent(new SensorProperty(QStringLiteral("used"), i18n("Used"),
                                      this)) {
    m_dev->setVariantType(static_cast<QVariant::Type>(QMetaType::QString));
    m_usePercent->setUnit(KSysGuard::UnitPercent);
    m_usePercent->setMax(100.0);

    SensorProperty* capacity = addBytesProperty(
        this, m_fields, QStringLiteral("capacity"), i18n("Capacity"));

    auto addUsageFields = [&](const QString& id, const QString& name) {
        SensorProperty* data =
            addBytesProperty(this, m_fields, id, name, capacity);
        addPercentageProperty(this, m_fields, id + QStringLiteral("Percent"),
                              i18n("%1 Percentage", name), data);
        const QString fragmentedId = id + QStringLiteral("Fragmented");
        const QString fragmentedName = i18n("%1 fragmented", name);
        SensorProperty* fragmented = addBytesProperty(
            this, m_fields, fragmentedId, fragmentedName, capacity);
        addPercentageProperty(
            this, m_fields, fragmentedId + QStringLiteral("Percent"),
            i18n("%1 Percentage", fragmentedName), fragmented);
    };
    addUsageFields(QStringLiteral("free"), i18n("Free"));
    addUsageFields(QStringLiteral("journal"), i18n("Journal"));
    addUsageFields(QStringLiteral("btree"), i18n("B-tree"));
    addUsageFields(QStringLiteral("user"), i18n("User"));
    addUsageFields(QStringLiteral("cached"), i18n("Cached"));
    addUsageFields(QStringLiteral("needDiscard"), i18n("Need discard"));
}

void DeviceSensorObject::update(const DeviceUsage& info) {
    setName(i18n("%1 (device_%2)", info.label, info.index));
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
