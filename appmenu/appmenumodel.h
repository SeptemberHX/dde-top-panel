/******************************************************************
 * Copyright 2016 Chinmoy Ranjan Pradhan <chinmoyrp65@gmail.com>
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

#pragma once

#include <QObject>
#include <QWindow>
#include <QDBusObjectPath>

class QMenu;
class QAction;
class QDBusServiceWatcher;
class DBusMenuImporter;

// Each panel supplies the window selected on its own screen.
class AppMenuModel final : public QObject
{
    Q_OBJECT
public:
    explicit AppMenuModel(QObject *parent);
    void setWinId(WId window);
    QList<QAction *> actions() const;

signals:
    void menuChanged();
    void activateAction(QAction *action);

private slots:
    void registered(uint window, const QString &service, const QDBusObjectPath &path);
    void unregistered(uint window);

private:
    void resolve();
    void bind(const QString &service, const QString &path);
    void clear();
    WId current = 0;
    QList<WId> candidates;
    quint64 generation = 0;
    QString serviceName, objectPath;
    DBusMenuImporter *importer = nullptr;
    QDBusServiceWatcher *watcher;
};
