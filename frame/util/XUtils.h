#pragma once

#include <QPixmap>
#include <QString>

class XUtils {
public:
    static QString getWindowName(int winId);
    static bool checkIfWinMaximum(int winId);
    static bool checkIfWinMinimun(int winId);
    static QPixmap getWindowIconNameX11(int winId);
    static QString getWindowAppName(int winId);
    static bool checkIfBadWindow(int winId);
    static int getWindowScreenNum(int winId);
};
