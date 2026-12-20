#pragma once
#include <QString>
class QMenu;
class QHBoxLayout;
class QWidget;

void startTrayHosts(QWidget *panel, QHBoxLayout *layout, QMenu *menu, const QString &host);
