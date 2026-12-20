#include "TrayHosts.h"
#include "util/CustomSettings.h"
#include <QApplication>
#include <QDir>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QMenu>
#include <QPluginLoader>
#include <QProcess>
#include <QSettings>
#include <QTimer>

namespace {
const QString root = "/usr/lib/dde-dock/plugins/";
const QStringList defaults = {"system-trays/libdock-network-plugin.so",
                              "system-trays/libsound.so", "libnotification.so", "libdatetime.so"};

QStringList enabledPlugins()
{
    QSettings settings("dde-top-panel", "top-panel");
    return settings.value("dock/plugins", defaults).toStringList();
}

QString label(const QString &file)
{
    static const QHash<QString, QString> names = {
        {"libdatetime", "日期与时间"}, {"libnotification", "通知中心"},
        {"libsound", "音量"}, {"libdock-network-plugin", "网络"},
        {"libpower", "电源"}, {"libbluetooth", "蓝牙"}, {"libkeyboard-layout", "键盘布局"},
        {"libapplication-tray", "应用托盘"}, {"libmedia", "媒体控制"},
        {"libddegrandsearch_dockplugin", "全局搜索"}, {"libdeepin-screen-recorder-plugin", "屏幕录制"},
        {"libprivate-lastore-tray", "软件更新"}, {"libuos-ai-fashion-card", "UOS AI"},
        {"libbrightness", "亮度"}, {"libshutdown", "关机"}, {"libeye-comfort-mode", "护眼模式"},
        {"libdock-clipboard-plugin", "剪贴板"}, {"libdnd-mode", "勿扰模式"},
        {"libairplane-mode", "飞行模式"}, {"libdde-disk-mount-plugin", "移动设备"},
        {"libdeepin-system-monitor-plugin", "系统监视器"}, {"libshot-start-plugin", "截图"},
        {"libshot-start-record-plugin", "录屏"}, {"libonboard", "屏幕键盘"},
        {"libdock-wirelesscasting-plugin", "无线投屏"}, {"libdock-update-plugin", "系统更新"}
    };
    const auto base = QFileInfo(file).baseName();
    if (QLocale().language() == QLocale::Chinese && names.contains(base)) return names.value(base);
    return base.mid(base.startsWith("lib") ? 3 : 0).replace('-', ' ');
}
}

void startTrayHosts(QWidget *panel, QHBoxLayout *layout, QMenu *menu, const QString &host)
{
    const auto enabled = enabledPlugins();
    QStringList files = enabled;
    for (const QString &dir : {QString(), QString("system-trays/")}) {
        for (const auto &file : QDir(root + dir).entryList({"*.so"}, QDir::Files))
            files.append(dir + file);
    }
    files.removeDuplicates();
    bool separated = false;
    for (const QString &name : files) {
        const QString path = QFileInfo(root + name).canonicalFilePath();
        if (!path.startsWith(root) || !path.endsWith(".so")) continue;
        const auto iid = QPluginLoader(path).metaData().value("IID").toString();
        if (!iid.startsWith("com.deepin.dock.PluginsItemInterface")) continue;
        if (!enabled.contains(name) && !separated) {
            menu->addSeparator();
            separated = true;
        }
        auto action = menu->addAction(label(name));
        action->setCheckable(true);
        action->setChecked(enabled.contains(name));
        action->setToolTip(path);
        auto status = [action](const char *cn,const char *en) {
            action->setStatusTip(QLocale().language() == QLocale::Chinese ? cn : en);
        };
        auto slot = new QWidget(panel);
        slot->setFixedSize(0, panel->height());
        slot->hide();
        layout->addWidget(slot);
        auto process = new QProcess(slot);
        process->setProcessChannelMode(QProcess::ForwardedErrorChannel);
        // A stop may still be pending when the user turns the switch back on.
        // Wait for the old helper to exit before reusing its native slot.
        auto stopping = new QTimer(process);
        stopping->setSingleShot(false);
        stopping->setInterval(1500);
        QObject::connect(stopping, &QTimer::timeout, process, &QProcess::kill);
        auto start = [=] {
            if (process->state() != QProcess::NotRunning || stopping->isActive()) return;
            status("暂无图标","No icon");
            process->start(host, {path, QString::number(slot->winId()), QString::number(panel->height())});
        };
        QObject::connect(process,&QProcess::started,process,[=] {
            if (stopping->isActive()) process->terminate();
        });
        QObject::connect(process, &QProcess::readyReadStandardOutput, action, [=] {
            while (process->canReadLine()) {
                const auto line = process->readLine().trimmed();
                if (!action->isChecked() || stopping->isActive() || !line.startsWith("width=")) continue;
                const int width = qBound(0,line.mid(6).toInt(),1024);
                slot->setFixedWidth(width);
                slot->setVisible(width > 0);
                if (width > 0) status("","");
                else status("暂无图标","No icon");
            }
        });
        QObject::connect(process, &QProcess::finished, action, [=](int code, QProcess::ExitStatus) {
            slot->hide();
            if (stopping->isActive()) {
                stopping->stop();
                if (action->isChecked()) start();
            } else if (action->isChecked()) {
                status("插件已退出","Stopped");
                qWarning() << "Dock plugin exited" << name << code;
            }
        });
        QObject::connect(qApp, &QCoreApplication::aboutToQuit, process, &QProcess::terminate);
        QObject::connect(CustomSettings::instance(), &CustomSettings::settingsChanged, process, [process] {
            if (process->state() == QProcess::Running) process->write("refresh\n");
        });
        QObject::connect(process,&QProcess::errorOccurred,action,[=](QProcess::ProcessError error) {
            if (error != QProcess::FailedToStart) return;
            stopping->stop();
            if (action->isChecked()) status("启动失败","Failed to start");
        });
        QObject::connect(action, &QAction::triggered, slot, [=](bool checked) {
            auto list = enabledPlugins();
            list.removeAll(name);
            if (checked) {
                list.append(name);
                start();
            } else {
                slot->hide();
                status("","");
                if (process->state() != QProcess::NotRunning) {
                    stopping->start();
                    if (process->state() == QProcess::Running) process->terminate();
                }
            }
            QSettings("dde-top-panel", "top-panel").setValue("dock/plugins", list);
        });
        if (action->isChecked()) start();
    }
}
