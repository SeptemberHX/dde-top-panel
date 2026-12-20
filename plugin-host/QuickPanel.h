#pragma once

#include <QtWidgets>
#include <DDciIcon>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <dde-dock/pluginsiteminterface_v3.h>

// The shell's surface compositor belongs to dde-shell. Use the same widgets
// through the official QWidget interface in the volume helper.
class QuickPanel final : public QWidget, public PluginProxyInterface {
    using Plugin = PluginsItemInterface;
    PluginProxyInterface *proxy;
    QGridLayout *grid = new QGridLayout(this);
    struct Cell {
        int row, column, span;
        QPointer<QWidget> widget;
    };
    QHash<Plugin *, Cell> cells;
public:
    std::function<void(QWidget *)> openDetail;
    QuickPanel(PluginProxyInterface *proxy, QWidget *volume) : proxy(proxy) {
        setFixedWidth(330);
        grid->setContentsMargins(10,10,10,10);
        grid->setSpacing(10);
        grid->setSizeConstraint(QLayout::SetFixedSize);
        addWidget(volume,4,0,4);
        load("system-trays/libdock-network-plugin.so",0,0,2);
        load("libeye-comfort-mode.so",0,2,2);
        load("libddegrandsearch_dockplugin.so",1,0,1);
        load("libdnd-mode.so",1,1,1);
        load("libshot-start-plugin.so",1,2,1);
        load("libshot-start-record-plugin.so",1,3,1);
        load("libdock-clipboard-plugin.so",2,0,1);
        load("libdeepin-system-monitor-plugin.so",2,1,1);
        load("libbrightness.so",3,0,4);

        auto footer = new QHBoxLayout;
        auto settings = footerButton("setting",tr("Settings"));
        auto power = footerButton("power",tr("Power"));
        footer->addWidget(settings);
        footer->addStretch();
        footer->addWidget(power);
        grid->addLayout(footer,5,0,1,4);
        connect(settings,&QToolButton::clicked,this,[this] {
            hide();
            QProcess::startDetached("/usr/bin/dde-control-center",{});
        });
        connect(power,&QToolButton::clicked,this,[this] {
            hide();
            QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(
                "org.deepin.dde.ShutdownFront1","/org/deepin/dde/ShutdownFront1",
                "org.deepin.dde.ShutdownFront1","Show"));
        });
    }
private:
    QToolButton *footerButton(const QString &name,const QString &label) {
        using Dtk::Gui::DDciIcon;
        auto button = new QToolButton(this);
        button->setAutoRaise(true);
        button->setAccessibleName(label);
        button->setFixedSize(30,30);
        button->setCursor(Qt::PointingHandCursor);
        DDciIcon icon("/usr/share/dde-shell/org.deepin.ds.dock.tray/icons/quickpanel-"+name+".dci");
        const auto theme = palette().window().color().lightness()<128 ? DDciIcon::Dark : DDciIcon::Light;
        button->setIcon(icon.pixmap(devicePixelRatioF(),16,theme));
        button->setIconSize({16,16});
        return button;
    }
    void load(const QString &name,int row,int column,int span) {
        auto loader = new QPluginLoader("/usr/lib/dde-dock/plugins/"+name,this);
        auto obj = loader->instance();
        PluginsItemInterfaceV2 *p = qobject_cast<PluginsItemInterfaceV3 *>(obj);
        if (!p) p = qobject_cast<PluginsItemInterfaceV2 *>(obj);
        if (p && !p->flags().testFlag(Dock::Type_Quick)) return;
        // The screen recorder exports only the original interface.
        Plugin *plugin = p;
        if (!plugin && name.startsWith("libshot-start-"))
            plugin = qobject_cast<Plugin *>(obj);
        if (!plugin) return;
        cells.insert(plugin,Cell{row,column,span,{}});
        plugin->init(this);
    }
    void addWidget(QWidget *widget,int row,int column,int span) {
        widget->setFixedSize(span*(Dock::QUICK_ITEM_SINGLE_WIDTH+10)-10,Dock::QUICK_ITEM_HEIGHT);
        grid->addWidget(widget,row,column,1,span);
        widget->show();
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const bool dark = palette().window().color().lightness()<128;
        p.setPen(QPen(QColor(0,0,0,dark ? 13 : 8),1./devicePixelRatioF()));
        p.setBrush(QColor(255,255,255,dark ? 13 : 77));
        for (int i=0;i<grid->count();++i) {
            if (auto widget = grid->itemAt(i)->widget()) p.drawRoundedRect(widget->geometry(),8,8);
        }
    }
    void itemAdded(Plugin *plugin,const QString &) override {
        auto &cell = cells[plugin];
        if (cell.widget) return;
        cell.widget = plugin->itemWidget(Dock::QUICK_ITEM_KEY);
        if (cell.widget) addWidget(cell.widget,cell.row,cell.column,cell.span);
    }
    void itemRemoved(Plugin *plugin,const QString &) override {
        auto &cell = cells[plugin];
        if (!cell.widget) return;
        grid->removeWidget(cell.widget);
        cell.widget->hide();
        cell.widget->setParent(nullptr);
        cell.widget.clear();
    }
    void itemUpdate(Plugin *plugin,const QString &) override {
        if (auto w = cells.value(plugin).widget) w->update();
    }
    void requestWindowAutoHide(Plugin *,const QString &,bool) override {}
    void requestRefreshWindowVisible(Plugin *,const QString &) override {}
    void requestSetAppletVisible(Plugin *p,const QString &key,bool visible) override {
        if (!visible) { hide(); return; }
        if (auto detail = p->itemPopupApplet(key); detail && openDetail) openDetail(detail);
    }
    void saveValue(Plugin *p,const QString &key,const QVariant &value) override {
        proxy->saveValue(p,key,value);
    }
    const QVariant getValue(Plugin *p,const QString &key,const QVariant &fallback) override {
        return proxy->getValue(p,key,fallback);
    }
    void removeValue(Plugin *p,const QStringList &keys) override { proxy->removeValue(p,keys); }
};
