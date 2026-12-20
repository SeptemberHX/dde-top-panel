#pragma once
#include <QPainter>
#include "util/CustomSettings.h"

inline void drawPanel(QPainter &p, const QRect &rect)
{
    const auto settings = CustomSettings::instance();
    QColor tint = settings->getPanelBgColor();
    if (settings->isFollowSystemTheme())
        tint = tint.lightness() > 128 ? QColor("#fbfcff") : QColor("#181c25");
    tint.setAlphaF(qBound(0., settings->getPanelOpacity() / 100., 1.));
    p.fillRect(rect, tint);
    const auto edge = tint.lightness() > 128 ? QColor(26,44,73,20) : QColor(255,255,255,24);
    const qreal hairline = 1.0 / p.device()->devicePixelRatioF();
    p.fillRect(QRectF(0, rect.height()-hairline, rect.width(), hairline), edge);
}

inline void drawPanelDivider(QPainter &p, const QRect &rect, QColor ink)
{
    const qreal scale = p.device()->devicePixelRatioF();
    const qreal top = qRound((rect.height() - 12) * scale / 2) / scale;
    ink.setAlpha(52);
    p.fillRect(QRectF(0, top, 1.0 / scale, 12), ink);
}
