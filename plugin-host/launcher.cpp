#include <dde-shell/containment.h>
#include <dde-shell/pluginloader.h>
#include <dde-shell/applet.h>
#include <QLoggingCategory>
#include <KX11Extras>
#include <QApplication>
#include <QLibrary>
#include <QQmlApplicationEngine>
#include <QScreen>
#include <QTranslator>
#include <QWindow>
#include <cstdlib>

// WindowedFrame comes from dde-launchpad. Isolate its process-wide singletons
// from the panel and avoid changing the bottom Dock's own launcher geometry.
int showLauncher(const QPoint &anchor)
{
    QLoggingCategory::setFilterRules("qml.debug=false\norg.deepin.dde.launchpad*.debug=false");
    QLibrary library("launchpadcommon.so");
    library.setLoadHints(QLibrary::PreventUnloadHint);
    if (!library.load()) {
        qWarning() << library.errorString();
        return 2;
    }
    QTranslator translator;
    if (translator.load(QLocale(), "org.deepin.ds.dock.launcherapplet", "_",
                        "/usr/share/dde-shell/org.deepin.ds.dock.launcherapplet/translations"))
        qApp->installTranslator(&translator);
    auto loader = ds::DPluginLoader::instance();
    auto root = qobject_cast<ds::DContainment *>(loader->rootApplet());
    if (!root) std::_Exit(2);
    auto apps = root->createApplet(ds::DAppletData(QStringLiteral("org.deepin.ds.dde-apps")));
    auto launcher = loader->loadApplet(ds::DAppletData(QStringLiteral("org.deepin.ds.dock.launcherapplet")));
    // load() binds the shared application model. The system Dock owns the
    // launcher D-Bus service, so leave LauncherItem::init() to dde-shell.
    if (!apps || !launcher || !apps->load() || !apps->init() || !launcher->load()) std::_Exit(2);
    QQmlApplicationEngine engine;
    engine.load(QUrl("qrc:/Launcher.qml"));
    auto window = qobject_cast<QWindow *>(engine.rootObjects().value(0));
    // The two shell-only actions require the running dde-shell applet context.
    if (!window) std::_Exit(2);
    for (const auto name : {"ShutdownBtn", "FullscreenBtn"}) {
        if (auto button = window->findChild<QObject *>(name)) button->setProperty("visible",false);
    }
    auto screen = QGuiApplication::screenAt(anchor);
    if (!screen) screen = QGuiApplication::primaryScreen();
    const QRect area = screen->availableGeometry().adjusted(10,10,-10,-10);
    window->setScreen(screen);
    window->resize(window->size().boundedTo(area.size()));
    window->setPosition(qBound(area.left(),anchor.x(),area.right()+1-window->width()),
                        qBound(area.top(),anchor.y(),area.bottom()+1-window->height()));
    window->show();
    KX11Extras::forceActiveWindow(window->winId());
    const int result = qApp->exec();
    window->hide();
    QGuiApplication::sync();
    // Deepin's launcher owns global QML models for the shell's full lifetime.
    // Their destructors double-free state in a standalone QQmlApplicationEngine.
    std::_Exit(result);
}
