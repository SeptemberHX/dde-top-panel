#include <QDBusConnection>
#include <QDBusMessage>
#include <QProcess>
#include <QDBusPendingCall>
//
// Created by septemberhx on 2020/5/26.
//

#include <QWidget>
#include <QWindow>
#include "ActiveWindowControlWidget.h"

#include <QMouseEvent>
#include <NETWM>
#include <QApplication>
#include <QScreen>
#include <QEvent>
#include <QMenu>
#include "panel/PanelStyle.h"
#include "util/XUtils.h"

namespace {
class PanelMenuBar final : public QMenuBar
{
public:
    using QMenuBar::QMenuBar;

protected:
    void paintEvent(QPaintEvent *event) override {
        QMenuBar::paintEvent(event);
        QPainter painter(this);
        drawPanelDivider(painter,rect(),CustomSettings::instance()->getActiveFontColor());
    }
    bool eventFilter(QObject *object,QEvent *event) override {
        // Qt positions a menu at the bottom of the text highlight, which is
        // inset vertically. Align the popup with the full panel instead.
        if (event->type() == QEvent::Show) {
            if (auto menu = qobject_cast<QMenu *>(object); menu && actions().contains(menu->menuAction())) {
                const auto y = mapToGlobal(QPoint(0,height()+4)).y();
                if (y+menu->height() <= screen()->availableGeometry().bottom()+1)
                    menu->move(menu->x(),y);
            }
        }
        return QMenuBar::eventFilter(object,event);
    }
};

class WindowCaption final : public QLabel
{
public:
    using QLabel::QLabel;

protected:
    void paintEvent(QPaintEvent *event) override
    {
        QLabel::paintEvent(event);
        if (text().isEmpty() || !contentsMargins().left()) return;
        QPainter painter(this);
        drawPanelDivider(painter, rect(), palette().windowText().color());
    }
};
}

ActiveWindowControlWidget::ActiveWindowControlWidget(QWidget *parent)
    : QWidget(parent)
    , mouseClicked(false)

{

    QPalette palette1 = this->palette();
    palette1.setColor(QPalette::Window, Qt::transparent);
    this->setPalette(palette1);

    this->m_layout = new QHBoxLayout(this);
    this->m_layout->setSpacing(9);
    this->m_layout->setContentsMargins(2, 0, 0, 0);
    this->setLayout(this->m_layout);

    this->m_iconLabel = new QLabel(this);
    this->m_iconLabel->setFixedSize(16, 16);
    m_iconLabel->setCursor(Qt::PointingHandCursor);
    this->m_iconLabel->setScaledContents(true);
    this->m_layout->addWidget(this->m_iconLabel);

    this->m_buttonWidget = new QOperationWidget(true, this);
    this->m_layout->addWidget(this->m_buttonWidget);

    this->m_appNameLabel = new QLabel(this);
    this->m_appNameLabel->setFixedHeight(22);
    this->m_layout->addWidget(this->m_appNameLabel);

    m_menuWidget = new PanelMenuBar(this);
    m_menuWidget->setNativeMenuBar(false);
    m_menuWidget->setFixedHeight(28);
    m_menuWidget->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);
    m_menuWidget->setCursor(Qt::PointingHandCursor);
    m_menuWidget->setAccessibleName(tr("Application menu"));
    m_menuWidget->hide();
    m_layout->addWidget(m_menuWidget);
    m_appMenuModel = new AppMenuModel(this);
    connect(m_appMenuModel,&AppMenuModel::menuChanged,this,&ActiveWindowControlWidget::updateMenu,Qt::QueuedConnection);
    connect(m_appMenuModel,&AppMenuModel::activateAction,this,[this](QAction *action) {
        if (!m_menuWidget->actions().contains(action)) return;
        m_menuWidget->show();
        m_menuWidget->setActiveAction(action);
    });

    this->m_winTitleLabel = new WindowCaption(this);
    this->m_winTitleLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    this->m_winTitleLabel->setTextFormat(Qt::PlainText);
    this->m_winTitleLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    this->m_appNameLabel->setTextFormat(Qt::PlainText);
    this->m_layout->addWidget(this->m_winTitleLabel);

    this->m_layout->addStretch();

    this->setButtonsVisible(false);
    setAttribute(Qt::WA_Hover);
    setMouseTracking(true);

    connect(this->m_buttonWidget, &QOperationWidget::maxButtonClicked, this, &ActiveWindowControlWidget::maxButtonClicked);
    connect(this->m_buttonWidget, &QOperationWidget::minButtonClicked, this, &ActiveWindowControlWidget::minButtonClicked);
    connect(this->m_buttonWidget, &QOperationWidget::closeButtonClicked, this, &ActiveWindowControlWidget::closeButtonClicked);

    connect(this, &ActiveWindowControlWidget::showOperationButtons, this, [this] {
        if (CustomSettings::instance()->isButtonOnLeft()) {
            this->m_buttonWidget->showWithAnimation();
        }
    });
    connect(this, &ActiveWindowControlWidget::hideOperationButtons, this, [this] {
        if (CustomSettings::instance()->isButtonOnLeft()) {
            this->m_buttonWidget->hideWithAnimation();
        }
    });
    // detect whether active window maximized signal
    connect(KX11Extras::self(), qOverload<WId, NET::Properties, NET::Properties2>(&KX11Extras::windowChanged), this, &ActiveWindowControlWidget::windowChanged);

    this->m_fixTimer = new QTimer(this);
    this->m_fixTimer->setSingleShot(true);
    this->m_fixTimer->setInterval(100);
    connect(this->m_fixTimer, &QTimer::timeout, this, &ActiveWindowControlWidget::activeWindowInfoChanged);
    // some applications like Gtk based and electron based seems still holds the focus after clicking the close button for a little while
    // Thus, we need to check the active window when some windows are closed.
    connect(KX11Extras::self(), &KX11Extras::windowRemoved, this->m_fixTimer, qOverload<>(&QTimer::start));
    connect(KX11Extras::self(), &KX11Extras::windowAdded, this->m_fixTimer, qOverload<>(&QTimer::start));

    applyCustomSettings(*CustomSettings::instance());
    this->m_buttonWidget->hide();
}

void ActiveWindowControlWidget::activeWindowInfoChanged() {
    int activeWinId = KX11Extras::activeWindow();
    const int output = currScreenNum();
    if (activeWinId == window()->winId()) return;
    if (activeWinId <= 0 || XUtils::getWindowScreenNum(activeWinId) != output) {
        // Focus can briefly disappear during Alt shortcuts or window switches.
        // Keep the last valid window on this output, never a stale XID.
        auto usable = [output](int id) {
            return id > 0 && XUtils::getWindowScreenNum(id) == output
                && !XUtils::checkIfWinMinimun(id);
        };
        activeWinId = currActiveWinId;
        while (!usable(activeWinId)) {
            if (activeIdStack.isEmpty()) {
                currActiveWinId = -1;
                setButtonsVisible(false);
                m_appNameLabel->setText(tr("Desktop"));
                m_winTitleLabel->setText(tr("Desktop"));
                m_iconLabel->setPixmap(QPixmap(CustomSettings::instance()->getActiveDefaultAppIconPath()));
                m_appMenuModel->setWinId(0);
                updateMenu();
                return;
            }
            activeWinId = activeIdStack.pop();
        }
    }

    if (activeWinId != this->currActiveWinId) {
        this->currActiveWinId = activeWinId;
        activeIdStack.removeAll(currActiveWinId);
        if (activeIdStack.size() >= 64) activeIdStack.removeFirst();
        activeIdStack.push(currActiveWinId);
    }

    this->setButtonsVisible(XUtils::checkIfWinMaximum(this->currActiveWinId));

    auto caption = XUtils::getWindowName(currActiveWinId);
    const auto appName = XUtils::getWindowAppName(currActiveWinId);
    if (CustomSettings::instance()->isShowAppNameInsteadIcon()) {
        for (const auto &sep : {QString(" - "), QString(" — "), QString(" – ")}) {
            if (caption.endsWith(sep + appName)) {
                caption.chop(sep.size() + appName.size());
                break;
            }
        }
    }
    m_winTitleLabel->setText(m_winTitleLabel->fontMetrics().elidedText(
        caption, Qt::ElideMiddle, screen()->geometry().width() / 3));

    if (!CustomSettings::instance()->isShowAppNameInsteadIcon())
        m_iconLabel->setPixmap(XUtils::getWindowIconNameX11(currActiveWinId));
    m_appNameLabel->setToolTip(appName);
    m_appNameLabel->setText(m_appNameLabel->fontMetrics().elidedText(
        appName, Qt::ElideRight, qMin(240,screen()->geometry().width()/4)));
    m_appMenuModel->setWinId(currActiveWinId);
    refreshMenuVisibility();
}

void ActiveWindowControlWidget::setButtonsVisible(bool visible) {
    if (CustomSettings::instance()->isShowControlButtons()) {
        if (visible) {
            emit showOperationButtons();
        } else {
            emit hideOperationButtons();
        }
    }
}

bool ActiveWindowControlWidget::event(QEvent *event) {
    const auto type = event->type();
    const bool result = QWidget::event(event);
    if (type == QEvent::HoverEnter || type == QEvent::HoverLeave ||
        (type == QEvent::HoverMove && m_menuWidget->isHidden() && !m_menuWidget->actions().isEmpty())) {
        refreshMenuVisibility();
    }
    return result;
}

void ActiveWindowControlWidget::maxButtonClicked() {
    if (XUtils::checkIfBadWindow(currActiveWinId)) return;
    if (XUtils::checkIfWinMaximum(currActiveWinId))
        KX11Extras::clearState(currActiveWinId, NET::Max);
    else
        KX11Extras::setState(currActiveWinId, NET::Max);
}

void ActiveWindowControlWidget::minButtonClicked() {
    if (XUtils::checkIfBadWindow(currActiveWinId)) return;
    KX11Extras::self()->minimizeWindow(this->currActiveWinId);
}

void ActiveWindowControlWidget::closeButtonClicked() {
    if (XUtils::checkIfBadWindow(currActiveWinId)) return;
    NETRootInfo(qApp->nativeInterface<QNativeInterface::QX11Application>()->connection(), NET::CloseWindow).closeWindowRequest(currActiveWinId);
}

void ActiveWindowControlWidget::maximizeWindow() {
    this->maxButtonClicked();
}

void ActiveWindowControlWidget::mouseDoubleClickEvent(QMouseEvent *event) {
    if (this->childAt(event->pos()) == nullptr) {
        this->maximizeWindow();
    }
    QWidget::mouseDoubleClickEvent(event);
}

void ActiveWindowControlWidget::updateMenu() {
    QList<QAction *> actions;
    for (auto action : m_appMenuModel->actions()) {
        const auto label = action->text().trimmed();
        if (label.isEmpty() || action->isSeparator() || !action->isVisible()) continue;
        actions.append(action);
    }
    if (actions != m_menuWidget->actions()) {
        for (auto old : m_menuWidget->actions()) {
            if (auto menu = old->menu()) {
                menu->removeEventFilter(m_menuWidget);
                menu->hide();
                disconnect(menu,&QMenu::aboutToHide,this,&ActiveWindowControlWidget::refreshMenuVisibility);
            }
            m_menuWidget->removeAction(old);
        }
        m_menuWidget->addActions(actions);
        for (auto action : actions) {
            if (auto menu = action->menu()) {
                menu->installEventFilter(m_menuWidget);
                connect(menu,&QMenu::aboutToHide,this,&ActiveWindowControlWidget::refreshMenuVisibility,Qt::QueuedConnection);
            }
        }
    }
    refreshMenuVisibility();
}

void ActiveWindowControlWidget::refreshMenuVisibility() {
    bool show = !m_menuWidget->actions().isEmpty();
    // Qt may deliver an enter to a child while changing native windows.
    // Test the entire strip, including the caption which the menu replaces.
    if (show && CustomSettings::instance()->isShowGlobalMenuOnHover()
        && !rect().contains(mapFromGlobal(QCursor::pos()))
        && XUtils::checkIfWinMaximum(currActiveWinId)) {
        show = false;
        for (auto action : m_menuWidget->actions()) {
            if (action->menu() && action->menu()->isVisible()) { show = true; break; }
        }
    }
    const bool duplicate = CustomSettings::instance()->isShowAppNameInsteadIcon()
        && (m_appNameLabel->text() == m_winTitleLabel->text() || m_appNameLabel->toolTip() == m_winTitleLabel->text());
    m_winTitleLabel->setVisible(!show && !duplicate);
    m_menuWidget->setVisible(show);
}

void ActiveWindowControlWidget::windowChanged(WId id, NET::Properties properties, NET::Properties2) {
    if (id != WId(currActiveWinId) && id != KX11Extras::activeWindow()) return;
    if (properties & (NET::WMGeometry | NET::WMName | NET::WMVisibleName | NET::WMState | NET::WMIcon))
        activeWindowInfoChanged();
}

void ActiveWindowControlWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        QWidget *pressedWidget = childAt(event->pos());
        if (pressedWidget == nullptr || pressedWidget == m_winTitleLabel) {
            this->mouseClicked = !this->mouseClicked;
        } else if (qobject_cast<QLabel*>(pressedWidget) == this->m_iconLabel) {
            const QPoint anchor = mapToGlobal(QPoint(m_iconLabel->x(), height()+10));
            auto process = findChild<QProcess *>("panelLauncher", Qt::FindDirectChildrenOnly);
            if (process && process->state() != QProcess::NotRunning) {
                process->terminate();
                event->accept();
                return;
            }
            process = new QProcess(this);
            process->setObjectName("panelLauncher");
            process->setProcessChannelMode(QProcess::ForwardedErrorChannel);
            auto finish = [process](int code) {
                if (code == 2) {
                    QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(
                        "org.deepin.dde.Launcher1", "/org/deepin/dde/Launcher1",
                        "org.deepin.dde.Launcher1", "Toggle"));
                }
                process->setObjectName({});
                process->deleteLater();
            };
            connect(process, &QProcess::finished, this, finish);
            connect(process, &QProcess::errorOccurred, this, [finish](QProcess::ProcessError error) {
                if (error == QProcess::FailedToStart) finish(2);
            });
            process->start(qApp->applicationDirPath()+"/dde-top-panel-plugin-host",
                           {"--launcher",QString::number(anchor.x()),QString::number(anchor.y())});
            event->accept();
            return;
        }
        if (currActiveWinId > 0) KX11Extras::activateWindow(currActiveWinId);
    }
    QWidget::mousePressEvent(event);
}

void ActiveWindowControlWidget::mouseReleaseEvent(QMouseEvent *event) {
    this->mouseClicked = false;
    QWidget::mouseReleaseEvent(event);
}

void ActiveWindowControlWidget::mouseMoveEvent(QMouseEvent *event) {
    if (this->mouseClicked && CustomSettings::instance()->isAllowDragWindowWhenMax()) {
        if (XUtils::checkIfWinMaximum(this->currActiveWinId)) {
            NETRootInfo ri(qApp->nativeInterface<QNativeInterface::QX11Application>()->connection(), NET::WMMoveResize);
            ri.moveResizeRequest(
                    this->currActiveWinId,
                    event->globalPosition().x() * this->devicePixelRatioF(),
                    (this->height() + event->globalPosition().y()) * this->devicePixelRatioF(),
                    NET::Move
            );
            this->mouseClicked = false;
        }
    }
    QWidget::mouseMoveEvent(event);
}

void ActiveWindowControlWidget::applyCustomSettings(const CustomSettings& settings) {
    // title
    QPalette palette = this->m_winTitleLabel->palette();
    QColor caption = settings.getActiveFontColor();
    caption.setAlpha(168);
    m_winTitleLabel->setContentsMargins(settings.isShowAppNameInsteadIcon() ? 10 : 0, 0, 0, 0);
    palette.setColor(QPalette::WindowText, caption);
    this->m_winTitleLabel->setPalette(palette);
    auto font = settings.getActiveFont();
    font.setPixelSize(13);
    font.setWeight(QFont::Normal);
    this->m_winTitleLabel->setFont(font);

    const auto ink = settings.getActiveFontColor();
    const bool lightText = ink.lightness() > 128;
    m_menuWidget->setFont(font);
    m_menuWidget->setStyleSheet(QString(R"(
        QMenuBar { background: transparent; border: none; spacing: 1px; color: %1;
                   padding: 2px 0 0 8px; font-size: 13px; }
        QMenuBar::item { background: transparent; border-radius: 6px; padding: 2px 9px; }
        QMenuBar::item:selected { background: rgba(%2, 27); }
        QMenuBar::item:pressed { background: rgba(%2, 46); }
        QMenuBar::item:disabled { color: rgba(%2, 100); }
        QToolButton { border: none; background: transparent; }
    )").arg(ink.name(),lightText ? "255,255,255" : "14,29,49"));

    // buttons
    this->m_buttonWidget->setVisible(CustomSettings::instance()->isButtonOnLeft() && CustomSettings::instance()->isShowControlButtons());
    this->m_buttonWidget->applyCustomSettings(settings);

    // show icons or app name
    palette = this->m_appNameLabel->palette();
    palette.setColor(QPalette::WindowText, settings.getActiveFontColor());
    this->m_appNameLabel->setPalette(palette);
    font.setPixelSize(13);
    font.setWeight(QFont::DemiBold);
    this->m_appNameLabel->setFont(font);
    if (settings.isShowAppNameInsteadIcon()) {
        if (settings.isShowLogoWithAppName()) {
            this->m_iconLabel->show();
            m_iconLabel->setPixmap(QIcon(settings.getActiveDefaultAppIconPath()).pixmap(m_iconLabel->size(), devicePixelRatioF()));
        } else {
            this->m_iconLabel->hide();
        }
        this->m_appNameLabel->show();
    } else {
        this->m_iconLabel->show();
        this->m_appNameLabel->hide();
    }
}

int ActiveWindowControlWidget::currScreenNum() {
    return QApplication::screens().indexOf(screen());
}
