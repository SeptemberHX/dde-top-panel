#include "panel/PanelStyle.h"
#include "QuickPanel.h"
#include <QtWidgets>
#include <DPlatformWindowHandle>
#include <KX11Extras>
#include <dde-dock/pluginsiteminterface_v3.h>
#include <sys/prctl.h>
#include <signal.h>
#include <unistd.h>

int showLauncher(const QPoint &anchor);
using Plugin = PluginsItemInterface;

class Item : public QWidget {
    Plugin *plugin;
    QString key;
    QPointer<QWidget> popup;
    const bool clock;
    PluginProxyInterface *proxy;
    QPointer<QuickPanel> quick;
public:
    Item(Plugin *plugin, const QString &key, QWidget *icon, QWidget *parent, PluginProxyInterface *proxy)
        : QWidget(parent), plugin(plugin), key(key), clock(plugin->pluginName() == "datetime"), proxy(proxy)
    {
        auto row = new QHBoxLayout(this);
        row->setContentsMargins(clock ? 10 : 5, 0, 5, 0);
        row->addWidget(icon, 0, Qt::AlignCenter);
        // Direct-action plugins handle clicks inside their own icon.
        const auto name = plugin->pluginName();
        icon->setAttribute(Qt::WA_TransparentForMouseEvents, name != "grand-search" && name != "system-monitor");
        setMinimumWidth(28);
        setCursor(Qt::PointingHandCursor);
        setMouseTracking(true);
    }
    void showApplet(bool visible) {
        if (!visible) {
            if (popup) popup->hide();
            return;
        }
        present(plugin->itemPopupApplet(key));
    }
    void present(QWidget *applet) {
        if (!applet) return;
        if (popup != applet) {
            if (popup) {
                popup->removeEventFilter(this);
                popup->hide();
            }
            popup = applet;
            popup->setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
            popup->setAttribute(Qt::WA_TranslucentBackground);
            popup->installEventFilter(this);
            connect(CustomSettings::instance(), &CustomSettings::opacityChanged,
                    popup, qOverload<>(&QWidget::update), Qt::UniqueConnection);
            if (!popup->property("panelStyled").toBool()) {
                popup->setProperty("panelStyled",true);
                auto handle = new Dtk::Widget::DPlatformWindowHandle(popup, popup);
                handle->setWindowRadius(12);
                handle->setEnableBlurWindow(true);
                handle->setBorderWidth(1);
                handle->setBorderColor(QColor(0,0,0,24));
                handle->setShadowRadius(28);
                handle->setShadowOffset(QPoint(0,6));
                handle->setShadowColor(QColor(0,0,0,62));
            }
        }
        popup->setScreen(screen());
        popup->adjustSize();
        positionPopup();
        popup->show();
    }
protected:
    void positionPopup() {
        constexpr int gap = 10;
        const auto anchor = mapToGlobal(QPoint(width()/2, height()+gap));
        const auto bounds = screen()->availableGeometry().adjusted(gap,gap,-gap,-gap);
        popup->move(qBound(bounds.left(),anchor.x()-popup->width()/2,
                           qMax(bounds.left(),bounds.right()+1-popup->width())),
                    qBound(bounds.top(),anchor.y(),
                           qMax(bounds.top(),bounds.bottom()+1-popup->height())));
    }
    bool eventFilter(QObject *object, QEvent *event) override {
        if (object == popup) {
            if (event->type() == QEvent::Resize) positionPopup();
            if (event->type() == QEvent::Paint) {
                const bool dark = popup->palette().window().color().lightness() < 128;
                QPainter p(popup);
                p.setRenderHint(QPainter::Antialiasing);
                p.setPen(Qt::NoPen);
                QColor tint = dark ? Qt::black : QColor(235,235,235);
                tint.setAlphaF(CustomSettings::instance()->getDockOpacity()/100.);
                if (!KX11Extras::compositingActive()) tint = popup->palette().window().color();
                p.setBrush(tint);
                p.drawRoundedRect(popup->rect(),12,12);
            } else if (event->type() == QEvent::Hide || event->type() == QEvent::Show) {
                update();
            }
        }
        return QWidget::eventFilter(object,event);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        if (clock) drawPanelDivider(p, rect(), palette().windowText().color());
        if (!underMouse() && (!popup || !popup->isVisible())) return;
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        auto color = palette().windowText().color();
        color.setAlpha(21);
        p.setBrush(color);
        p.drawRoundedRect(rect().adjusted(clock ? 4 : 1,3,-1,-3),6,6);
    }
    void enterEvent(QEnterEvent *) override { update(); }
    void leaveEvent(QEvent *) override { update(); }
    void mouseReleaseEvent(QMouseEvent *event) override {
        if (event->button() != Qt::LeftButton || !rect().contains(event->position().toPoint())) return;
        auto command = QProcess::splitCommand(plugin->itemCommand(key));
        if (command.isEmpty()) {
            if (popup && popup->isVisible()) return showApplet(false);
            if (plugin->pluginName() == "sound") {
                if (!quick) {
                    if (auto volume = plugin->itemWidget(Dock::QUICK_ITEM_KEY)) {
                        quick = new QuickPanel(proxy,volume);
                        quick->openDetail = [item = QPointer<Item>(this)](QWidget *detail) {
                            if (item) item->present(detail);
                        };
                    }
                }
                if (quick) return present(quick);
            }
            showApplet(true);
        } else {
            const QString program = command.takeFirst();
            QProcess::startDetached(program, command);
        }
    }
    void contextMenuEvent(QContextMenuEvent *event) override {
        QMenu menu;
        auto json = QJsonDocument::fromJson(plugin->itemContextMenu(key).toUtf8());
        for (const auto &entry : json.object()["items"].toArray()) {
            auto item = entry.toObject();
            if (item["itemText"].toString().isEmpty()) {
                menu.addSeparator();
                continue;
            }
            auto action = menu.addAction(item["itemText"].toString());
            action->setData(item["itemId"].toString());
            action->setEnabled(item["isActive"].toBool(true));
            action->setCheckable(item["isCheckable"].toBool());
            action->setChecked(item["checked"].toBool());
        }
        if (auto action = menu.exec(event->globalPos()))
            plugin->invokedMenuItem(key, action->data().toString(), action->isChecked());
    }
};

class Host : public QWidget, public PluginProxyInterface {
    QSettings settings{"dde-top-panel","dock-plugins"};
    QHash<QString, Item*> items;
    QHBoxLayout *row = new QHBoxLayout(this);
    int lastWidth = -1;
public:
    Host(QWindow *parent, int height) {
        setAttribute(Qt::WA_TranslucentBackground);
        setWindowFlags(Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
        row->setContentsMargins(0,0,0,0);
        row->setSpacing(2);
        setFixedHeight(height);
        winId();
        windowHandle()->setParent(parent);
        move(0,0);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        drawPanel(painter, rect());
    }
    void syncWidth() {
        const int w = items.isEmpty() ? 0 : row->sizeHint().width();
        if (lastWidth == w) return;
        lastWidth = w;
        setFixedWidth(w);
        setVisible(w>0);
        printf("width=%d\n", w);
        fflush(stdout);
    }
    void itemAdded(Plugin *p,const QString &k) override {
        if (items.contains(k)) return;
        auto icon = p->itemWidget(k);
        if (!icon) return;
        auto item = new Item(p,k,icon,this,this);
        items.insert(k,item);
        row->addWidget(item);
        item->show();
        QTimer::singleShot(0,this,&Host::syncWidth);
    }
    void itemUpdate(Plugin *,const QString &k) override {
        if (auto item = items.value(k)) item->update();
        QTimer::singleShot(0,this,&Host::syncWidth);
    }
    void itemRemoved(Plugin *,const QString &k) override {
        if (auto item = items.take(k)) {
            item->showApplet(false);
            row->removeWidget(item);
            item->hide();
            for (auto child : item->findChildren<QWidget*>(Qt::FindDirectChildrenOnly)) child->setParent(nullptr);
            item->deleteLater();
            syncWidth();
        }
    }
    void requestWindowAutoHide(Plugin *,const QString &,bool) override {}
    void requestRefreshWindowVisible(Plugin *,const QString &) override {}
    void requestSetAppletVisible(Plugin *,const QString &k,bool v) override {
        if (auto item = items.value(k)) item->showApplet(v);
    }
    void saveValue(Plugin *p,const QString &k,const QVariant &v) override {
        settings.setValue(p->pluginName()+"/"+k,v);
        settings.sync();
    }
    const QVariant getValue(Plugin *p,const QString &k,const QVariant &v) override {
        return settings.value(p->pluginName()+"/"+k,v);
    }
    void removeValue(Plugin *p,const QStringList &keys) override {
        if (keys.isEmpty()) settings.remove(p->pluginName());
        for (const auto &k : keys) settings.remove(p->pluginName()+"/"+k);
        settings.sync();
    }
};

int main(int argc,char **argv)
{
    prctl(PR_SET_PDEATHSIG,SIGTERM);
    QApplication app(argc,argv);
    if (argc != 4 || !QGuiApplication::platformName().contains("xcb")) return 1;
    app.setQuitOnLastWindowClosed(false);
    if (QString::fromLocal8Bit(argv[1]) == "--launcher")
        return showLauncher({QString(argv[2]).toInt(), QString(argv[3]).toInt()});
    app.setProperty(Dock::DOCK_API_VERSION_PROPERTY.constData(), DOCK_API_VERSION);
    app.setProperty(PROP_POSITION,QVariant::fromValue(Dock::Top));
    app.setProperty(PROP_DISPLAY_MODE,QVariant::fromValue(Dock::Fashion));
    QTranslator translator;
    if (translator.load(QLocale(),"dde-dock","_","/usr/share/dde-dock/translations"))
        app.installTranslator(&translator);
    QScopedPointer<QWindow> parent(QWindow::fromWinId(QString(argv[2]).toULongLong()));
    if (!parent) return 1;
    Host host(parent.data(),QString(argv[3]).toInt());
    QObject::connect(CustomSettings::instance(), &CustomSettings::opacityChanged,
                     &host, qOverload<>(&QWidget::update));
    QPluginLoader loader(QString::fromLocal8Bit(argv[1]));
    auto obj = loader.instance();
    Plugin *plugin = qobject_cast<PluginsItemInterfaceV3*>(obj);
    if (!plugin) plugin = qobject_cast<PluginsItemInterfaceV2*>(obj);
    if (!plugin) plugin = qobject_cast<PluginsItemInterface*>(obj);
    if (!plugin) {
        qWarning() << loader.fileName() << loader.errorString();
        return 1;
    }
    qInfo() << "Hosting" << loader.fileName() << plugin->pluginName();
    QSocketNotifier input(STDIN_FILENO, QSocketNotifier::Read);
    QObject::connect(&input, &QSocketNotifier::activated, &host, [&host] {
        char buffer[256];
        if (read(STDIN_FILENO, buffer, sizeof buffer) <= 0) std::_Exit(0);
        CustomSettings::instance()->readSettings();
        host.update();
    });
    plugin->init(&host);
    // Let the official widgets choose their compact, single-row layout.
    if (auto v2 = qobject_cast<PluginsItemInterfaceV2*>(obj)) {
        auto send = [v2](const QString &type, const QJsonValue &data) {
            QJsonObject msg{{Dock::MSG_TYPE, type}, {Dock::MSG_DATA, data}};
            v2->message(QString::fromUtf8(QJsonDocument(msg).toJson(QJsonDocument::Compact)));
        };
        send(Dock::MSG_DOCK_FASHION_MODE, true);
        send(Dock::MSG_APPLET_CONTAINER, Dock::APPLET_CONTAINER_DOCK);
        send(Dock::MSG_SET_APPLET_MIN_HEIGHT, qMin(400, host.screen()->availableGeometry().height()-20));
        send(Dock::MSG_DOCK_PANEL_SIZE_CHANGED, QJsonObject{
            {"width", host.screen()->geometry().width()}, {"height", host.height()}});
    }
    return app.exec();
}
