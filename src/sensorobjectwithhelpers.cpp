module;

#include <ksysguard/systemstats/AggregateSensor.h>
#include <ksysguard/systemstats/SensorObject.h>

export module SensorObjectWithHelpers;

import UsageType;

using namespace KSysGuard;

export void setBytes(SensorProperty* property, uint64_t bytes) {
    property->setValue(QVariant::fromValue(static_cast<qulonglong>(bytes)));
}

export void setUsage(const QHash<QString, SensorProperty*>& fields,
                     const QString& id, const UsageType& usage) {
    setBytes(fields.value(id), usage.data);
    setBytes(fields.value(id + QStringLiteral("Fragmented")), usage.fragmented);
}

export class SensorObjectWithHelpers : public SensorObject {
  public:
    using SensorObject::SensorObject;

  protected:
    void setSensorPrefixes(const QString& prefix) {
        const QList<SensorProperty*> properties = sensors();
        for (SensorProperty* property : properties)
            property->setPrefix(prefix);
    }

    SensorProperty* addBytesProperty(QHash<QString, SensorProperty*>& fields,
                                     const QString& id, const QString& name,
                                     SensorProperty* maxProperty = nullptr) {
        auto* property = new SensorProperty(id, name, this);
        property->setUnit(KSysGuard::UnitByte);
        property->setVariantType(
            static_cast<QVariant::Type>(QMetaType::ULongLong));
        property->setShortName(name);
        if (maxProperty)
            property->setMax(maxProperty);
        fields.insert(id, property);
        return property;
    }

    SensorProperty*
    addPercentageProperty(QHash<QString, SensorProperty*>& fields,
                          const QString& id, const QString& name,
                          SensorProperty* base) {
        auto* property = new PercentageSensor(this, id, name);
        property->setShortName(base->info().shortName);
        property->setBaseSensor(base);
        fields.insert(id, property);
        return property;
    }
};
