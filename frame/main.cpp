#include "../desktop/PanelGeometry.h"
#include "panel/PanelStyle.h"
#include <QApplication>
#include <QFile>
#include <QtDBus>
#include <QScreen>
#include <QWindow>
#include <QTranslator>
#include <unistd.h>
#include <QContextMenuEvent>
#include <QPainter>
#include <KX11Extras>
#include <KWindowSystem>
#include <KWindowEffects>
#include <DGuiApplicationHelper>
#include "ActiveWindowControlWidget.h"
#include "mainsettingwidget.h"

#include "panel/TrayHosts.h"

class Panel : public QWidget {
    Q_OBJECT
    QRect dock;
    void position() {
        QRect r = screen()->geometry();
        const auto overlap = r.intersected(dock);
        if (!CustomSettings::instance()->isIgnoreDock() && overlap.height() > overlap.width()) {
            if (overlap.left() == r.left()) r.setLeft(overlap.right()+1);
            else if (overlap.right() == r.right()) r.setRight(overlap.left()-1);
        }
        setFixedWidth(r.width());
        move(r.topLeft());
        KX11Extras::setExtendedStrut(winId(), 0,0,0, 0,0,0, r.y()+height(),r.x(),r.right(), 0,0,0);
    }
private slots:
    void dockChanged(const QString &interface, const QVariantMap &properties) {
        if (interface != "org.deepin.dde.Dock1" || !properties.contains("geometry")) return;
        dock = qdbus_cast<QRect>(properties.value("geometry"));
        position();
    }
public:
    Panel(QScreen *output, MainSettingWidget *settings)
        : QWidget(nullptr, Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus),
          settings(settings)
    {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_X11NetWmWindowTypeDock);
        setFixedHeight(CustomSettings::instance()->getPanelHeight());
        auto layout = new QHBoxLayout(this);
        layout->setContentsMargins(10, 0, 8, 0);
        layout->setSpacing(1);
        auto active = new ActiveWindowControlWidget(this);
        layout->addWidget(active, 1);
        if (output == qApp->primaryScreen()) {
            plugins = new QMenu(QCoreApplication::translate("TopPanelSettings","Plugins"), this);
            startTrayHosts(this, layout, plugins, qApp->applicationDirPath()+"/dde-top-panel-plugin-host");
            settings->setPluginMenu(plugins);
        }
        auto buttons = new QOperationWidget(false, this);
        buttons->setFixedWidth(84);
        layout->addWidget(buttons);
        buttons->hide();
        connect(buttons, &QOperationWidget::closeButtonClicked, active, &ActiveWindowControlWidget::closeButtonClicked);
        connect(buttons, &QOperationWidget::maxButtonClicked, active, &ActiveWindowControlWidget::maxButtonClicked);
        connect(buttons, &QOperationWidget::minButtonClicked, active, &ActiveWindowControlWidget::minButtonClicked);
        connect(active, &ActiveWindowControlWidget::showOperationButtons, buttons, [buttons] {
            if (!CustomSettings::instance()->isButtonOnLeft()) buttons->show();
        });
        connect(active, &ActiveWindowControlWidget::hideOperationButtons, buttons, &QWidget::hide);
        auto refresh = [this, active, buttons] {
            auto config = CustomSettings::instance();
            buttons->applyCustomSettings(*config);
            buttons->hide();
            active->applyCustomSettings(*config);
            active->activeWindowInfoChanged();
            update();
        };
        connect(CustomSettings::instance(), &CustomSettings::settingsChanged, this, refresh);
        connect(CustomSettings::instance(), &CustomSettings::opacityChanged,this,qOverload<>(&QWidget::update));
        connect(Dtk::Gui::DGuiApplicationHelper::instance(), &Dtk::Gui::DGuiApplicationHelper::themeTypeChanged, this, refresh);
        connect(KX11Extras::self(), &KX11Extras::activeWindowChanged, active, &ActiveWindowControlWidget::activeWindowInfoChanged);
        auto bus = QDBusConnection::sessionBus();
        const QString service = "org.deepin.dde.Dock1", path = "/org/deepin/dde/Dock1";
        bus.connect(service,path,"org.freedesktop.DBus.Properties","PropertiesChanged",
                    this,SLOT(dockChanged(QString,QVariantMap)));
        auto request = QDBusMessage::createMethodCall(service,path,"org.freedesktop.DBus.Properties","Get");
        request << service << "geometry";
        auto watcher = new QDBusPendingCallWatcher(bus.asyncCall(request),this);
        connect(watcher,&QDBusPendingCallWatcher::finished,this,[this,watcher,service] {
            QDBusPendingReply<QDBusVariant> reply = *watcher;
            if (reply.isValid()) dockChanged(service,{{"geometry",reply.value().variant()}});
            watcher->deleteLater();
        });
        setScreen(output);
        KX11Extras::setType(winId(), NET::Dock);
        KX11Extras::setOnAllDesktops(winId(), true);
        position();
        show();
        KWindowEffects::enableBlurBehind(windowHandle(), true);
        connect(output, &QScreen::geometryChanged, this, &Panel::position);
        connect(CustomSettings::instance(), &CustomSettings::settingsChanged,this,&Panel::position);
        refresh();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        drawPanel(painter, rect());
    }
    void contextMenuEvent(QContextMenuEvent *event) override {
        QMenu menu;
        if (plugins) menu.addMenu(plugins);
        auto colors = menu.addAction(QLocale().language() == QLocale::Chinese ? QStringLiteral("彩色窗口按钮") : QStringLiteral("Colored window buttons"));
        colors->setCheckable(true);
        colors->setChecked(CustomSettings::instance()->colorControls());
        connect(colors, &QAction::triggered, CustomSettings::instance(), &CustomSettings::setColorControls);
        menu.addSeparator();
        menu.addAction(QCoreApplication::translate("TopPanelSettings","Settings"),
                       settings, &MainSettingWidget::showSettings);
        menu.addAction(QCoreApplication::translate("TopPanelSettings","Restart"), this, [] {
            QCoreApplication::exit(42);
        });
        menu.exec(event->globalPos());
    }
private:
    MainSettingWidget *settings;
    QMenu *plugins = nullptr;
};

int main(int argc, char **argv)
{
    QApplication::setAttribute(Qt::AA_DontUseNativeMenuBar);
    QApplication app(argc,argv);
    app.setApplicationName("dde-top-panel");
    app.setApplicationVersion("0.6.8");
    app.setApplicationDisplayName("DDE Top Panel");
    app.setQuitOnLastWindowClosed(false);
    if (!KWindowSystem::isPlatformX11()) {
        qCritical("Deepin top panel requires X11");
        return 1;
    }
    QTranslator translator;
    if (translator.load(QLocale(), "dde-top-panel", "_", app.applicationDirPath()+"/../share/dde-top-panel/translations"))
        app.installTranslator(&translator);
    auto bus = QDBusConnection::sessionBus();
    const QString service = TopPanel::service;
    if (bus.isConnected() && !bus.registerService(service)) {
        if (bus.interface()->isServiceRegistered(service).value()) {
            auto request = QDBusMessage::createMethodCall(service,"/Settings",service,"showSettings");
            bus.call(request,QDBus::NoBlock);
            return 0;
        }
        qWarning() << bus.lastError();
    }
    MainSettingWidget settings;
    bus.registerObject("/Settings",&settings,QDBusConnection::ExportScriptableSlots);
    QList<Panel*> panels;
    auto rebuild = [&] {
        qDeleteAll(panels);
        panels.clear();
        QList<QRect> occupied;
        for (auto output : app.screens()) {
            if (occupied.contains(output->geometry())) continue;
            occupied.append(output->geometry());
            panels.append(new Panel(output, &settings));
        }
    };
    QObject::connect(&app, &QGuiApplication::screenAdded, &app, rebuild);
    QObject::connect(&app, &QGuiApplication::screenRemoved, &app, rebuild);
    QObject::connect(&app, &QGuiApplication::primaryScreenChanged, &app, rebuild);
    rebuild();
    if (app.arguments().contains("--settings")) settings.show();
    int result = app.exec();
    qDeleteAll(panels);
    if (result == 42) {
        // Preserve the PID for systemd and release the old X11 windows first.
        bus.unregisterService(service);
        const auto binary = QFile::encodeName(app.applicationFilePath());
        execl(binary.constData(),binary.constData(),static_cast<char *>(nullptr));
        qCritical("Failed to restart panel");
        return 1;
    }
    return result;
}

#include "main.moc"
