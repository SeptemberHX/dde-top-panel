#include "PanelGeometry.h"
#include <QDBusConnectionInterface>
#include <QDBusServiceWatcher>
#include <QGuiApplication>
#include <QWidget>
#include <dfm-base/dfm_desktop_defines.h>
#include <dfm-base/interfaces/screen/abstractscreen.h>
#include <dfm-framework/event/event.h>
#include <dfm-framework/lifecycle/plugin.h>

using namespace dfmbase::DesktopFrameProperty;

class DesktopInset final : public dpf::Plugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.deepin.plugin.desktop" FILE "desktop.json")

    static constexpr auto core = "ddplugin_core";
    static constexpr auto availableChanged = "signal_DesktopFrame_AvailableGeometryChanged";
    const QStringList topics {availableChanged, "signal_DesktopFrame_GeometryChanged",
                              "signal_DesktopFrame_WindowBuilded"};
    QDBusServiceWatcher *watcher = nullptr;
    bool active = false;

    void refresh() {
        if (active) apply(true);
    }

    void apply(bool reserve) {
        const auto roots = dpfSlotChannel->push(core, "slot_DesktopFrame_RootWindows").value<QList<QWidget *>>();
        bool changed = false;
        for (auto root : roots) {
            if (!root) continue;
            const auto name = root->property(kPropScreenName).toString();
            auto screen = dpfSlotChannel->push(core, "slot_ScreenProxy_Screen", name).value<dfmbase::ScreenPointer>();
            if (!screen) continue;
            // DDE computes this directly from the Dock. Never subtract from our
            // previous result or change the full-screen wallpaper geometry.
            QRect area = screen->availableGeometry();
            if (reserve) area.setTop(qMax(area.top(), screen->geometry().top() + TopPanel::height));
            if (!area.isValid() || area == root->property(kPropScreenAvailableGeometry).toRect()) continue;
            root->setProperty(kPropScreenAvailableGeometry, area);
            changed = true;
        }
        if (changed) dpfSignalDispatcher->publish(core, availableChanged);
    }

public:
    bool start() override {
        if (QGuiApplication::platformName() != "xcb") return true;
        auto bus = QDBusConnection::sessionBus();
        if (!bus.isConnected()) return true;
        watcher = new QDBusServiceWatcher(TopPanel::service, bus, QDBusServiceWatcher::WatchForOwnerChange, this);
        connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
                [this](const QString &, const QString &, const QString &owner) {
            active = !owner.isEmpty();
            apply(active);
        });
        for (const auto &topic : topics)
            dpfSignalDispatcher->subscribe(core, topic, this, &DesktopInset::refresh);
        active = bus.interface()->isServiceRegistered(TopPanel::service).value();
        refresh();
        return true;
    }

    void stop() override {
        if (!watcher) return;
        delete watcher;
        watcher = nullptr;
        for (const auto &topic : topics)
            dpfSignalDispatcher->unsubscribe(core, topic, this, &DesktopInset::refresh);
        if (active) {
            active = false;
            apply(false);
        }
    }
};

#include "DesktopInset.moc"
