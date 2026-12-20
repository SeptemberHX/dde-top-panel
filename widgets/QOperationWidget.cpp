#include "QOperationWidget.h"
#include "util/CustomSettings.h"

#include <QHBoxLayout>
#include <QPainter>
#include <QPropertyAnimation>
#include <QToolButton>

namespace {
enum class Action { Close, Restore, Minimize };

class WindowButton final : public QToolButton {
public:
    WindowButton(Action action, QWidget *parent)
        : QToolButton(parent), action(action), hover(this)
    {
        setFixedSize(28, 28);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::NoFocus);
        hover.setDuration(125);
        hover.setEasingCurve(QEasingCurve::OutCubic);
        connect(&hover, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
            progress = value.toReal();
            update();
        });
        setAccessibleName(action == Action::Close ? tr("Close") :
                          action == Action::Restore ? tr("Restore") : tr("Minimize"));
    }

protected:
    void enterEvent(QEnterEvent *event) override {
        QToolButton::enterEvent(event);
        fadeTo(1);
    }
    void leaveEvent(QEvent *event) override {
        QToolButton::leaveEvent(event);
        fadeTo(0);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.translate(width()/2., height()/2.);
        const bool dark = property("dark").toBool();
        const bool color = property("color").toBool();
        const QColor accent = action == Action::Close ? QColor("#ef6672") :
                              action == Action::Restore ? QColor("#31b995") : QColor("#f1ab3e");
        const QColor neutral = dark ? QColor("#e1eaf6") : QColor("#25354b");
        const qreal t = isDown() ? 1.0 : progress;
        const qreal radius = isDown() ? 9.0 : 10.0 + t;
        QColor fill = color ? accent : neutral;
        fill.setAlphaF(color ? (dark ? .30 : .21) + t*.28 : .075 + t*.10);
        if (action == Action::Close && t > 0 && CustomSettings::instance()->isButtonHighlight()) {
            const auto highlight = CustomSettings::instance()->getButtonHighLightColor();
            fill.setRedF(fill.redF()*(1-t) + highlight.redF()*t);
            fill.setGreenF(fill.greenF()*(1-t) + highlight.greenF()*t);
            fill.setBlueF(fill.blueF()*(1-t) + highlight.blueF()*t);
            fill.setAlphaF(.22 + .65*t);
        }
        auto edge = fill;
        edge.setAlphaF(color ? .22 + .15*t : .08);
        p.setPen(QPen(edge, 1.0 / devicePixelRatioF()));
        p.setBrush(fill);
        p.drawEllipse(QPointF(), radius, radius);
        if (!icon().isNull()) {
            icon().paint(&p, QRect(-8,-8,16,16));
            return;
        }

        QColor ink = neutral;
        if (color) {
            if (action == Action::Close) ink = dark ? "#ffb9c0" : "#a12a42";
            if (action == Action::Restore) ink = dark ? "#96f5d7" : "#116b59";
            if (action == Action::Minimize) ink = dark ? "#ffdb98" : "#875107";
        }
        if (action == Action::Close && t > .6 && CustomSettings::instance()->isButtonHighlight())
            ink = fill.lightness() < 145 ? Qt::white : Qt::black;
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(ink, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        if (action == Action::Close) {
            p.drawLine(QLineF(-4.25,-4.25,4.25,4.25));
            p.drawLine(QLineF(-4.25,4.25,4.25,-4.25));
        } else if (action == Action::Restore) {
            p.drawPolyline(QPolygonF{{-.5,-4.5},{4.5,-4.5},{4.5,.5}});
            p.drawPolyline(QPolygonF{{.5,4.5},{-4.5,4.5},{-4.5,-.5}});
        } else {
            p.drawLine(QLineF(-5,0,5,0));
        }
    }

private:
    void fadeTo(qreal end) {
        hover.stop();
        hover.setStartValue(progress);
        hover.setEndValue(end);
        hover.start();
    }
    Action action;
    QVariantAnimation hover;
    qreal progress = 0;
};
}

QOperationWidget::QOperationWidget(bool leftSide, QWidget *parent)
    : QWidget(parent), animation(new QPropertyAnimation(this, "maximumWidth", this))
{
    // Clip the row during transitions without resizing the individual hit targets.
    auto row = new QWidget(this);
    auto layout = new QHBoxLayout(row);
    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(0);
    closeButton = new WindowButton(Action::Close, row);
    maxButton = new WindowButton(Action::Restore, row);
    minButton = new WindowButton(Action::Minimize, row);
    layout->addWidget(leftSide ? closeButton : minButton);
    layout->addWidget(maxButton);
    layout->addWidget(leftSide ? minButton : closeButton);
    row->setFixedSize(layout->sizeHint());
    expandedWidth = row->width();
    setFixedHeight(row->height());
    setMaximumWidth(expandedWidth);
    setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Fixed);
    connect(closeButton, &QToolButton::clicked, this, &QOperationWidget::closeButtonClicked);
    connect(maxButton, &QToolButton::clicked, this, &QOperationWidget::maxButtonClicked);
    connect(minButton, &QToolButton::clicked, this, &QOperationWidget::minButtonClicked);
    animation->setDuration(145);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    connect(animation, &QPropertyAnimation::finished, this, [this] {
        if (!maximumWidth()) hide();
        emit animationFinished();
    });
}

void QOperationWidget::animateWidth(int target)
{
    if (animation->state() == QAbstractAnimation::Running && animation->endValue() == target) return;
    animation->stop();
    if (isHidden() && target > 0) {
        setMaximumWidth(0);
        show();
    }
    if (maximumWidth() == target) return;
    animation->setStartValue(maximumWidth());
    animation->setEndValue(target);
    animation->start();
}

void QOperationWidget::hideWithAnimation() { animateWidth(0); }
void QOperationWidget::showWithAnimation() { animateWidth(expandedWidth); }

void QOperationWidget::applyCustomSettings(const CustomSettings &settings)
{
    const bool color = settings.colorControls();
    auto style = [&](QToolButton *button, const QString &path) {
        button->setProperty("color", color);
        button->setProperty("dark", settings.getPanelBgColor().lightness() < 128);
        button->setIcon(path.startsWith(":/icons/") ? QIcon() : QIcon(path));
        button->update();
    };
    style(closeButton, settings.getActiveCloseIconPath());
    style(maxButton, settings.getActiveUnmaximizedIconPath());
    style(minButton, settings.getActiveMinimizedIconPath());
}
