module;

#include <ksysguard/formatter/Unit.h>
#include <ksysguard/systemstats/AggregateSensor.h>
#include <ksysguard/systemstats/SensorObject.h>
#include <ksysguard/systemstats/SensorProperty.h>

#include <QHash>
#include <QString>
#include <QVariant>

#include <cstdint>

export module SensorPropertyHelpers;

import UsageType;

using namespace KSysGuard;

export SensorProperty* addBytesProperty(SensorObject* object,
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

export void addPercentageProperty(SensorObject* object,
                                  QHash<QString, SensorProperty*>& fields,
                                  const QString& id, const QString& name,
                                  SensorProperty* base) {
    auto* property = new PercentageSensor(object, id, name);
    property->setShortName(base->info().shortName);
    property->setBaseSensor(base);
    fields.insert(id, property);
}

export void setBytes(SensorProperty* property, uint64_t bytes) {
    property->setValue(QVariant::fromValue(static_cast<qulonglong>(bytes)));
}

export void setUsage(const QHash<QString, SensorProperty*>& fields,
                     const QString& id, const UsageType& usage) {
    setBytes(fields.value(id), usage.data);
    setBytes(fields.value(id + QStringLiteral("Fragmented")), usage.fragmented);
}
