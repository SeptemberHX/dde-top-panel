#include "XUtils.h"
#include "CustomSettings.h"
#include <KWindowInfo>
#include <KX11Extras>
#include <QApplication>
#include <QScreen>
#include <QRegularExpression>

QString XUtils::getWindowName(int winId) {
    KWindowInfo info(winId, NET::WMVisibleName);
    if (info.valid()) {
        return info.visibleName();
    }
    return QString();
}

bool XUtils::checkIfBadWindow(int winId) {
    if (winId <= 0) return true;
    KWindowInfo info(winId, NET::WMGeometry);
    return !info.valid();
}

bool XUtils::checkIfWinMaximum(int winId) {
    if (winId <= 0) return false;
    KWindowInfo info(winId, NET::WMState);
    return info.valid() && !info.isMinimized() && (info.state() & NET::Max) == NET::Max;
}

QPixmap XUtils::getWindowIconNameX11(int winId) {
    // Skip the generic X icon so the configured launcher remains the fallback.
    const auto icon = KX11Extras::icon(winId, 48, 48, true,
        KX11Extras::NETWM | KX11Extras::WMHints | KX11Extras::ClassHint);
    if (!icon.isNull()) return icon;
    return QPixmap(CustomSettings::instance()->getActiveDefaultAppIconPath());
}

int XUtils::getWindowScreenNum(int winId) {
    KWindowInfo info(winId, NET::WMGeometry);
    if (info.valid()) {
        QRect r = info.geometry();
        int maxPartScreenNum = -1;
        int maxPartArea = 0;
        int i = 0;
        for (const QScreen* screen : QApplication::screens()) {
            QRect intR = screen->geometry().intersected(r);
            auto area = intR.isEmpty() ? 0 : intR.height() * intR.width();
            if (area > maxPartArea) {
                maxPartScreenNum = i;
                maxPartArea = area;
            }
            ++i;
        }
        return maxPartScreenNum;
    }

    return -1;
}

bool XUtils::checkIfWinMinimun(int winId) {
    if (winId <= 0) return false;
    KWindowInfo info(winId, NET::WMState);
    if (info.valid()) {
        return info.isMinimized();
    }
    return false;
}

QString XUtils::getWindowAppName(int winId) {
    KWindowInfo info(winId, NET::WMName);
    if (info.valid()) {
        QString name = info.name();
        if (name.contains(QRegularExpression("[–—-]"))) {
            QString tmpName = name.split(QRegularExpression("[–—-]")).last();
            return tmpName.trimmed();
        } else {
            return name;
        }
    }
    return "";
}
