/******************************************************************
 * Copyright 2016 Kai Uwe Broulik <kde@privat.broulik.de>
 * Copyright 2016 Chinmoy Ranjan Pradhan <chinmoyrp65@gmail.com>
 *
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License or (at your option) version 3 or any later version
 * accepted by the membership of KDE e.V. (or its successor approved
 * by the membership of KDE e.V.), which shall act as a proxy
 * defined in Section 14 of version 3 of the license.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 ******************************************************************/

#include "appmenumodel.h"
#include "dbusmenuimporter.h"
#include <KX11Extras>
#include <NETWM>
#include <QApplication>
#include <QMenu>
#include <QTimer>
#include <QtDBus>
#include <xcb/xcb.h>

namespace {
const QString registrar = "com.canonical.AppMenu.Registrar";
const QString registrarPath = "/com/canonical/AppMenu/Registrar";
}

AppMenuModel::AppMenuModel(QObject *parent)
    : QObject(parent), watcher(new QDBusServiceWatcher(this))
{
    auto bus = QDBusConnection::sessionBus();
    watcher->setConnection(bus);
    watcher->addWatchedService(registrar);
    connect(watcher,&QDBusServiceWatcher::serviceOwnerChanged,this,
            [this](const QString &name,const QString &,const QString &owner) {
        if (name == registrar) resolve();
        else if (name == serviceName && owner.isEmpty()) clear();
    });
    bus.connect(registrar,registrarPath,registrar,"WindowRegistered",
                this,SLOT(registered(uint,QString,QDBusObjectPath)));
    bus.connect(registrar,registrarPath,registrar,"WindowUnregistered",
                this,SLOT(unregistered(uint)));
    connect(KX11Extras::self(),&KX11Extras::windowRemoved,this,[this](WId id) {
        if (current == id) setWinId(0);
        else if (candidates.contains(id)) resolve();
    });
    connect(KX11Extras::self(),&KX11Extras::windowChanged,this,
            [this](WId id,NET::Properties,NET::Properties2 properties) {
        if (candidates.contains(id) && (properties & (NET::WM2AppMenuServiceName |
            NET::WM2AppMenuObjectPath | NET::WM2TransientFor))) resolve();
    });
}

void AppMenuModel::setWinId(WId window)
{
    if (current == window) return;
    current = window;
    clear();
    resolve();
}

void AppMenuModel::resolve()
{
    const auto serial = ++generation;
    candidates.clear();
    if (!current) return;
    auto x11 = qApp->nativeInterface<QNativeInterface::QX11Application>();
    auto connection = x11->connection();
    const auto root = xcb_setup_roots_iterator(xcb_get_setup(connection)).data->root;
    // Prefer this window's menu, then the parent of a dialog. Guard against
    // malformed transient chains and never query the root window.
    for (WId id=current; id && id!=root && !candidates.contains(id) && candidates.size()<16;) {
        candidates.append(id);
        NETWinInfo info(connection,id,root,NET::Properties(),
                        NET::WM2AppMenuServiceName | NET::WM2AppMenuObjectPath | NET::WM2TransientFor);
        const auto service = QString::fromUtf8(info.appMenuServiceName());
        const auto path = QString::fromUtf8(info.appMenuObjectPath());
        if (!service.isEmpty() && !path.isEmpty()) {
            bind(service,path);
            return;
        }
        id = info.transientFor();
    }
    clear();
    // Some exporters register only on D-Bus. Ignore replies for old windows.
    for (auto id : std::as_const(candidates)) {
        auto request = QDBusMessage::createMethodCall(registrar,registrarPath,registrar,"GetMenuForWindow");
        request << uint(id);
        auto pending = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(request,1000),this);
        connect(pending,&QDBusPendingCallWatcher::finished,this,[this,pending,serial,id] {
            QDBusPendingReply<QString,QDBusObjectPath> reply = *pending;
            pending->deleteLater();
            if (serial != generation || !reply.isValid() || reply.argumentAt<0>().isEmpty()) return;
            if (id == current || !importer) bind(reply.argumentAt<0>(),reply.argumentAt<1>().path());
        });
    }
}

void AppMenuModel::registered(uint window,const QString &service,const QDBusObjectPath &path)
{
    if (current && (window == current || (candidates.contains(window) && !importer))) {
        ++generation;
        bind(service,path.path());
    }
}

void AppMenuModel::unregistered(uint window)
{
    if (candidates.contains(window)) {
        ++generation;
        clear();
    }
}

void AppMenuModel::clear()
{
    if (!importer) return;
    watcher->removeWatchedService(serviceName);
    importer->disconnect(this);
    importer->deleteLater();
    importer = nullptr;
    serviceName.clear();
    objectPath.clear();
    emit menuChanged();
}

void AppMenuModel::bind(const QString &service,const QString &path)
{
    if (service.isEmpty() || !path.startsWith('/')) return;
    if (serviceName == service && objectPath == path) return;
    clear();
    serviceName = service;
    objectPath = path;
    watcher->addWatchedService(service);
    importer = new DBusMenuImporter(service,path,this);
    connect(importer,&DBusMenuImporter::actionActivationRequested,this,&AppMenuModel::activateAction);
    connect(importer,&DBusMenuImporter::menuUpdated,this,[this](QMenu *menu) {
        if (menu != importer->menu()) return;
        for (auto action : menu->actions()) {
            if (action->menu() && action->menu()->isEmpty()) importer->updateMenu(action->menu());
            connect(action,&QAction::changed,this,&AppMenuModel::menuChanged,Qt::UniqueConnection);
            connect(action,&QAction::destroyed,this,&AppMenuModel::menuChanged,Qt::UniqueConnection);
        }
        emit menuChanged();
    });
}

QList<QAction *> AppMenuModel::actions() const
{
    return importer ? importer->menu()->actions() : QList<QAction *>{};
}
