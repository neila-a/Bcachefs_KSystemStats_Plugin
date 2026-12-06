module;

#include <ksysguard/formatter/Unit.h>
#include <ksysguard/systemstats/AggregateSensor.h>
#include <ksysguard/systemstats/SensorContainer.h>
#include <ksysguard/systemstats/SensorObject.h>
#include <ksysguard/systemstats/SensorProperty.h>

#include <QCryptographicHash>
#include <QHash>
#include <QString>
#include <QVariant>

#include <KLocalizedString>

export module VolumeSensorObject;

import FsUsage;
import SensorObjectWithHelpers;

using namespace KSysGuard;

export class VolumeSensorObject : public SensorObjectWithHelpers {
  public:
    explicit VolumeSensorObject(const QString& mountpoint,
                                SensorContainer* parent);

    void update(const FsUsage& usage);

  private:
    QHash<QString, SensorProperty*> m_fields;
};

VolumeSensorObject::VolumeSensorObject(const QString& mountpoint,
                                       SensorContainer* parent)
    : SensorObjectWithHelpers(QString::number(qHash(mountpoint), 36),
                              mountpoint, parent) {
    SensorProperty* size =
        addBytesProperty(m_fields, QStringLiteral("size"), i18n("Size"));

    SensorProperty* used =
        addBytesProperty(m_fields, QStringLiteral("used"), i18n("Used"), size);
    addPercentageProperty(m_fields, QStringLiteral("usedPercent"),
                          i18n("Used Percentage"), used);

    SensorProperty* free =
        addBytesProperty(m_fields, QStringLiteral("free"), i18n("Free"), size);
    addPercentageProperty(m_fields, QStringLiteral("freePercent"),
                          i18n("Free Percentage"), free);

    SensorProperty* cached = addBytesProperty(
        m_fields, QStringLiteral("cached"), i18n("Cached"), size);
    addPercentageProperty(m_fields, QStringLiteral("cachedPercent"),
                          i18n("Cached Percentage"), cached);

    SensorProperty* pending =
        addBytesProperty(m_fields, QStringLiteral("pendingReconcile"),
                         i18n("Pending reconcile"), size);
    addPercentageProperty(m_fields, QStringLiteral("pendingReconcilePercent"),
                          i18n("Pending reconcile Percentage"), pending);

    setSensorPrefixes(mountpoint);
}

void VolumeSensorObject::update(const FsUsage& usage) {
#define setByte(field)                                                         \
    setBytes(m_fields.value(QStringLiteral(#field)), usage.field)

    setByte(size);
    setByte(used);
    setByte(free);
    setByte(cached);
    setByte(pendingReconcile);
}
