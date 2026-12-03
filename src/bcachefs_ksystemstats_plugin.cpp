#include <ksysguard/systemstats/SensorPlugin.h>

#include <KPluginFactory>

using namespace KSysGuard;

class Bcachefs_KSystemStats_Plugin : public SensorPlugin {
    Q_OBJECT
public:
    explicit Bcachefs_KSystemStats_Plugin(QObject *parent, const QVariantList &args)
        : SensorPlugin(parent, args)
    {
    }
};

K_PLUGIN_CLASS_WITH_JSON(Bcachefs_KSystemStats_Plugin, "metadata.json")

#include "bcachefs_ksystemstats_plugin.moc"
