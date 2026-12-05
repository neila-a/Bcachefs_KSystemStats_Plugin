#include <ksysguard/systemstats/SensorContainer.h>
#include <ksysguard/systemstats/SensorPlugin.h>

#include <KPluginFactory>

#include <QVariant>

import BcachefsSensorContainer;

using namespace KSysGuard;

class Bcachefs_KSystemStats_Plugin : public SensorPlugin {
    Q_OBJECT
  public:
    explicit Bcachefs_KSystemStats_Plugin(QObject* parent,
                                          const QVariantList& args)
        : SensorPlugin(parent, args),
          m_container(new BcachefsSensorContainer(this)) {
        m_container->refresh();
    }

    void update() override { m_container->refresh(); }

  private:
    BcachefsSensorContainer* const m_container = nullptr;
};

K_PLUGIN_CLASS_WITH_JSON(Bcachefs_KSystemStats_Plugin, "metadata.json")

#include "bcachefs_ksystemstats_plugin.moc"
