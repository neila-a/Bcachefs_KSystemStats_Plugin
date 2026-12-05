module;

#include <ksysguard/formatter/Unit.h>
#include <ksysguard/systemstats/AggregateSensor.h>
#include <ksysguard/systemstats/SensorContainer.h>
#include <ksysguard/systemstats/SensorObject.h>
#include <ksysguard/systemstats/SensorProperty.h>

#include <QHash>
#include <QString>
#include <QVariant>

#include <KLocalizedString>

export module VolumeSensorObject;

import FsUsage;
import SensorPropertyHelpers;

using namespace KSysGuard;

export class VolumeSensorObject : public SensorObject {
  public:
    explicit VolumeSensorObject(const QString& mountpoint,
                                SensorContainer* parent);

    void update(const FsUsage& usage);

    static QString idForMountpoint(const QString& mountpoint);

  private:
    QHash<QString, SensorProperty*> m_fields;
};

VolumeSensorObject::VolumeSensorObject(const QString& mountpoint,
                                       SensorContainer* parent)
    : SensorObject(idForMountpoint(mountpoint), mountpoint, parent) {
    SensorProperty* size = addBytesProperty(
        this, m_fields, QStringLiteral("size"), i18n("Size"));
    SensorProperty* used = addBytesProperty(this, m_fields,
                                            QStringLiteral("used"),
                                            i18n("Used"), size);
    addPercentageProperty(this, m_fields, QStringLiteral("usedPercent"),
                          i18n("Used Percentage"), used);
    SensorProperty* free = addBytesProperty(
        this, m_fields, QStringLiteral("free"), i18n("Free"), size);
    addPercentageProperty(this, m_fields, QStringLiteral("freePercent"),
                          i18n("Free Percentage"), free);
    SensorProperty* cached =
        addBytesProperty(this, m_fields, QStringLiteral("cached"),
                         i18n("Cached"), size);
    addPercentageProperty(this, m_fields, QStringLiteral("cachedPercent"),
                          i18n("Cached Percentage"), cached);
    SensorProperty* pending =
        addBytesProperty(this, m_fields, QStringLiteral("pendingReconcile"),
                         i18n("Pending reconcile"), size);
    addPercentageProperty(this, m_fields,
                          QStringLiteral("pendingReconcilePercent"),
                          i18n("Pending reconcile Percentage"), pending);
}

void VolumeSensorObject::update(const FsUsage& usage) {
    setBytes(m_fields.value(QStringLiteral("size")), usage.size);
    setBytes(m_fields.value(QStringLiteral("used")), usage.used);
    setBytes(m_fields.value(QStringLiteral("free")), usage.free);
    setBytes(m_fields.value(QStringLiteral("cached")), usage.cached);
    setBytes(m_fields.value(QStringLiteral("pendingReconcile")),
             usage.pendingReconcile);
}

QString VolumeSensorObject::idForMountpoint(const QString& mountpoint) {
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
