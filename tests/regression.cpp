#include "util/CustomSettings.h"
#include "panel/TrayHosts.h"
#include <QtWidgets>

#define CHECK(test) do { if (!(test)) { qCritical() << #test << "failed at line" << __LINE__; return 1; } } while (false)

static bool waitUntil(const std::function<bool()> &ready)
{
    QElapsedTimer elapsed;
    elapsed.start();
    while (!ready() && elapsed.elapsed() < 3000) {
        QCoreApplication::processEvents();
        QThread::msleep(10);
    }
    return ready();
}

int main(int argc, char **argv)
{
    QTemporaryDir sandbox;
    CHECK(sandbox.isValid());
    qputenv("XDG_CONFIG_HOME",sandbox.path().toUtf8());
    qputenv("QT_QPA_PLATFORM","offscreen");
    QApplication app(argc,argv);
    QSettings prefs("dde-top-panel","top-panel");
    CHECK(prefs.fileName().startsWith(sandbox.path()+"/"));
    prefs.setValue("panel/opacity",80);
    prefs.setValue("dock/plugins",QStringList{});
    prefs.sync();
    auto config = CustomSettings::instance();
    CHECK(config->followsDockOpacity());
    auto appearance = [config](double alpha) {
        return QMetaObject::invokeMethod(config,"appearanceChanged",Qt::DirectConnection,
            Q_ARG(QString,QStringLiteral("org.deepin.dde.Appearance1")),
            Q_ARG(QVariantMap,(QVariantMap{{"Opacity",alpha}})));
    };
    CHECK(appearance(.4) && config->getPanelOpacity()==40);
    CHECK(appearance(-1.) && config->getPanelOpacity()==40);
    config->setPanelOpacity(67);
    CHECK(appearance(.3) && config->getPanelOpacity()==67);
    config->readSettings();
    CHECK(!config->followsDockOpacity() && config->getPanelOpacity()==67);
    config->setFollowDockOpacity(true);
    CHECK(config->getPanelOpacity()==30);
    config->setFollowDockOpacity(false);
    CHECK(config->getPanelOpacity()==67);

    // Use real plugin metadata but a dummy process, never a live desktop plugin.
    if (!QFile::exists("/usr/lib/dde-dock/plugins/libdatetime.so")) return 77;
    QFile helper(sandbox.filePath("dde-top-panel-plugin-host"));
    CHECK(helper.open(QIODevice::WriteOnly));
    helper.write("#!/bin/sh\necho width=37\nexec sleep 10\n");
    helper.close();
    CHECK(helper.setPermissions(QFile::ReadOwner | QFile::ExeOwner));
    QWidget panel;
    QHBoxLayout row(&panel);
    QMenu menu;
    startTrayHosts(&panel,&row,&menu,helper.fileName());
    QAction *clock = nullptr;
    for (auto action : menu.actions())
        if (action->toolTip().endsWith("/libdatetime.so")) clock = action;
    CHECK(clock && !clock->isChecked());
    auto visible = [&] {
        for (auto proc : panel.findChildren<QProcess *>()) {
            auto slot = qobject_cast<QWidget *>(proc->parent());
            if (proc->state()==QProcess::Running && !slot->isHidden() && slot->width()==37) return true;
        }
        return false;
    };
    clock->trigger();
    for (int i=0;i<4;++i) {
        clock->trigger();
        clock->trigger();
        CHECK(waitUntil(visible));
    }
    clock->trigger();
    CHECK(waitUntil([&] {
        for (auto proc : panel.findChildren<QProcess *>())
            if (proc->state()!=QProcess::NotRunning) return false;
        return true;
    }));
    CHECK(!visible() && prefs.value("dock/plugins").toStringList().isEmpty());
    return 0;
}
