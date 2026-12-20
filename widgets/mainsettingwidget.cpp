#include "mainsettingwidget.h"
#include "QOperationWidget.h"
#include "panel/PanelStyle.h"
#include <QtWidgets>

namespace {
QString text(const char *cn, const char *en)
{
    return QString::fromUtf8(QLocale().language() == QLocale::Chinese ? cn : en);
}

class NavigationButton : public QPushButton {
    int index;
public:
    NavigationButton(const QString &name, int index) : QPushButton(name), index(index) {
        setFixedHeight(42);
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const bool dark = qApp->palette().window().color().lightness() < 128;
        const QColor accent(dark ? "#a4ccff" : "#145fd1");
        p.setPen(Qt::NoPen);
        if (hasFocus() && testAttribute(Qt::WA_KeyboardFocusChange)) p.setPen(accent);
        p.setBrush(isChecked() ? QColor(dark ? "#253f68" : "#d9e8ff") :
                   underMouse() ? QColor(dark ? "#292e38" : "#ffffff") : QColor(Qt::transparent));
        p.drawRoundedRect(rect().adjusted(1,1,-1,-1),9,9);
        const QColor ink = isChecked() ? accent : palette().buttonText().color();
        p.setPen(ink);
        auto f = font();
        f.setWeight(isChecked() ? QFont::DemiBold : QFont::Normal);
        p.setFont(f);
        p.drawText(rect().adjusted(42,0,-4,0),Qt::AlignVCenter,QPushButton::text());
        p.translate(13,height()/2-9);
        p.setPen(QPen(ink,1.5,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        if (index == 2) {
            for (int x : {1,11})
                for (int y : {1,11}) p.drawRoundedRect(QRectF(x,y,6,6),1.5,1.5);
        } else {
            p.drawRoundedRect(QRectF(1,2,16,14),3,3);
            if (index == 3) {
                p.drawEllipse(QPointF(6,7),1.4,1.4);
                p.drawPolyline(QPolygonF{{2,14},{7,10},{10,12},{14,8},{17,11}});
            } else {
                p.drawLine(1,7,17,7);
                if (index == 1) {
                    p.drawPoint(QPointF(5,4.5));
                    p.drawPoint(QPointF(8,4.5));
                } else p.drawLine(6,7,6,16);
            }
        }
    }
};

class Switch : public QCheckBox {
public:
    Switch() {
        setCursor(Qt::PointingHandCursor);
        setFixedSize(40,26);
    }
    bool hitButton(const QPoint &pos) const override { return rect().contains(pos); }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        if (!isEnabled()) p.setOpacity(.45);
        p.setPen(Qt::NoPen);
        p.setBrush(isChecked() ? QColor("#2875ee") : QColor("#99a5b7"));
        p.drawRoundedRect(QRectF(2,3,36,20),10,10);
        p.setBrush(Qt::white);
        p.drawEllipse(QPointF(isChecked()?28:12,13),8,8);
        if (hasFocus() && testAttribute(Qt::WA_KeyboardFocusChange)) {
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor("#2875ee"),1));
            p.drawRoundedRect(QRectF(.5,1,39,24),12,12);
        }
    }
};

class Preview : public QWidget {
    QOperationWidget *left = new QOperationWidget(true,this);
    QOperationWidget *right = new QOperationWidget(false,this);
public:
    Preview() {
        setFixedHeight(118);
        left->setAttribute(Qt::WA_TransparentForMouseEvents);
        right->setAttribute(Qt::WA_TransparentForMouseEvents);
        connect(CustomSettings::instance(), &CustomSettings::settingsChanged, this, &Preview::refresh);
        connect(CustomSettings::instance(), &CustomSettings::opacityChanged, this, qOverload<>(&QWidget::update));
        refresh();
    }
    void refresh() {
        const auto settings = CustomSettings::instance();
        for (auto row : {left,right}) {
            row->setFixedWidth(84);
            row->applyCustomSettings(*settings);
            row->setVisible(settings->isShowControlButtons() && (row == left) == settings->isButtonOnLeft());
        }
        left->move(settings->isShowAppNameInsteadIcon() && !settings->isShowLogoWithAppName() ? 10 : 36,0);
        right->move(width()-94,0);
        update();
    }
    void resizeEvent(QResizeEvent *) override { refresh(); }
    void enterEvent(QEnterEvent *) override { update(); }
    void leaveEvent(QEvent *) override { update(); }
    void paintEvent(QPaintEvent *) override {
        const auto settings = CustomSettings::instance();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QPainterPath clip;
        clip.addRoundedRect(rect(),13,13);
        p.setClipPath(clip);
        const qreal w = width(), h = height();
        QLinearGradient sky(0,0,w*.14,h);
        sky.setColorAt(0,QColor("#779be8"));
        sky.setColorAt(.64,QColor("#c4cffb"));
        sky.setColorAt(1,QColor("#ffdfce"));
        p.fillRect(rect(),sky);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#fff1d8"));
        p.drawEllipse(QPointF(w*.74,70),17,17);
        auto ridge = [&](QColor color, qreal y, qreal crest, qreal valley, qreal end) {
            QPainterPath path;
            path.moveTo(0,y);
            path.cubicTo(w*.23,crest,w*.38,valley,w*.6,valley);
            path.cubicTo(w*.78,valley,w*.88,end-25,w,end);
            path.lineTo(w,h); path.lineTo(0,h);
            p.fillPath(path,color);
        };
        ridge(QColor("#94a8e1"),76,37,93,79);
        ridge(QColor("#597bc1"),68,75,125,88);
        ridge(QColor("#35558f"),100,61,153,108);
        drawPanel(p,QRect(0,0,width(),28));
        int x = 12;
        if (!settings->isShowAppNameInsteadIcon() || settings->isShowLogoWithAppName()) {
            QIcon(settings->getActiveDefaultAppIconPath()).paint(&p,QRect(x,6,16,16));
            x += 24;
        }
        if (!left->isHidden()) x += 90;
        auto f = font();
        f.setPixelSize(13);
        f.setWeight(QFont::DemiBold);
        p.setFont(f);
        p.setPen(settings->getActiveFontColor());
        const bool menu = !settings->isShowGlobalMenuOnHover() || underMouse();
        if (settings->isShowAppNameInsteadIcon() || !menu) {
            const auto title = settings->isShowAppNameInsteadIcon() ? text("文件管理器","Files") : text("主目录","Home");
            p.drawText(QRect(x,0,160,28),Qt::AlignVCenter,title);
            x += p.fontMetrics().horizontalAdvance(title)+10;
        }
        if (menu) {
            drawPanelDivider(p,QRect(x,0,1,28),settings->getActiveFontColor());
            f.setWeight(QFont::Normal);
            p.setFont(f);
            x += 8;
            for (const auto &label : {text("文件","File"),text("编辑","Edit"),text("视图","View"),text("帮助","Help")}) {
                const auto w = p.fontMetrics().horizontalAdvance(label)+18;
                if (x+w > width()-(right->isHidden()?60:150)) break;
                p.drawText(QRect(x,0,w,28),Qt::AlignCenter,label);
                x += w+1;
            }
        }
        p.drawText(QRect(0,0,width()-(right->isHidden()?14:100),28),
                   Qt::AlignRight | Qt::AlignVCenter, QTime::currentTime().toString("hh:mm"));
    }
};

QVBoxLayout *card(QVBoxLayout *page)
{
    auto box = new QFrame;
    box->setObjectName("card");
    auto rows = new QVBoxLayout(box);
    rows->setContentsMargins(16,2,16,2);
    rows->setSpacing(0);
    page->addWidget(box);
    return rows;
}

QWidget *row(QVBoxLayout *rows, const QString &label, QWidget *control, const QString &hint = {})
{
    auto widget = new QWidget;
    auto line = new QHBoxLayout(widget);
    line->setContentsMargins(0,7,0,7);
    line->setSpacing(12);
    widget->setMinimumHeight(hint.isEmpty() ? 46 : 61);
    auto labels = new QVBoxLayout;
    labels->setSpacing(3);
    labels->addWidget(new QLabel(label));
    if (!hint.isEmpty()) {
        auto sub = new QLabel(hint);
        sub->setObjectName("hint");
        sub->setWordWrap(true);
        labels->addWidget(sub);
    }
    line->addLayout(labels,1);
    control->setAccessibleName(label);
    line->addWidget(control);
    rows->addWidget(widget);
    return widget;
}

Switch *toggle(QVBoxLayout *rows, const QString &title, bool state,
               void (CustomSettings::*setter)(bool), const QString &hint = {})
{
    auto sw = new Switch;
    sw->setChecked(state);
    row(rows,title,sw,hint);
    QObject::connect(sw,&QCheckBox::clicked,CustomSettings::instance(),setter);
    return sw;
}

void colorPicker(QVBoxLayout *rows, const QString &title,
                 const QColor &(CustomSettings::*getter)() const,
                 void (CustomSettings::*setter)(const QColor &))
{
    auto button = new QPushButton;
    button->setCursor(Qt::PointingHandCursor);
    auto settings = CustomSettings::instance();
    auto refresh = [=] {
        const auto color = (settings->*getter)();
        QPixmap sample(36,36);
        sample.fill(Qt::transparent);
        QPainter p(&sample);
        p.setRenderHint(QPainter::Antialiasing);
        p.setBrush(color);
        p.setPen(QPen(QColor(115,125,145,105),2));
        p.drawEllipse(2,2,32,32);
        p.end();
        button->setIcon(sample);
        button->setText(color.name().toUpper());
    };
    QObject::connect(button,&QPushButton::clicked,button,[=] {
        auto value = QColorDialog::getColor((settings->*getter)(), button->window(),title);
        if (value.isValid()) (settings->*setter)(value);
    });
    QObject::connect(settings,&CustomSettings::settingsChanged,button,refresh);
    refresh();
    row(rows,title,button);
}
}

MainSettingWidget::MainSettingWidget(QWidget *parent) : QWidget(parent)
{
    auto config = CustomSettings::instance();
    setWindowTitle(text("顶部面板设置","Top Panel Settings"));
    setWindowIcon(QIcon(":/icons/launcher.svg"));
    setObjectName("preferences");
    resize(766,qMin(636,screen()->availableGeometry().height()-90));
    setMinimumSize(680,480);
    auto root = new QHBoxLayout(this);
    root->setContentsMargins(0,0,0,0);
    root->setSpacing(0);
    auto sidebar = new QFrame;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(186);
    root->addWidget(sidebar);
    auto rail = new QVBoxLayout(sidebar);
    rail->setContentsMargins(14,25,14,18);
    rail->setSpacing(6);
    auto brand = new QHBoxLayout;
    auto logo = new QLabel;
    logo->setPixmap(QIcon(":/icons/launcher.svg").pixmap(32,32));
    auto title = new QLabel(text("顶部面板","Top Panel"));
    title->setObjectName("brand");
    brand->addSpacing(7);
    brand->addWidget(logo);
    brand->addSpacing(4);
    brand->addWidget(title,1);
    rail->addLayout(brand);
    rail->addSpacing(20);

    auto pages = new QStackedWidget;
    root->addWidget(pages,1);
    auto group = new QButtonGroup(this);
    auto page = [&](const QString &name) {
        auto tab = new NavigationButton(name,pages->count());
        rail->addWidget(tab);
        group->addButton(tab,pages->count());
        if (pages->count()==0) tab->setChecked(true);
        auto scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        scroll->setFrameStyle(QFrame::NoFrame);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        auto body = new QWidget;
        body->setObjectName("page");
        auto content = new QVBoxLayout(body);
        content->setContentsMargins(26,23,26,24);
        content->setSpacing(13);
        auto heading = new QLabel(name);
        heading->setObjectName("heading");
        content->addWidget(heading);
        scroll->setWidget(body);
        pages->addWidget(scroll);
        return content;
    };
    connect(group,&QButtonGroup::idClicked,pages,&QStackedWidget::setCurrentIndex);
    auto appearance = page(text("面板外观","Appearance"));
    auto preview = new Preview;
    appearance->addWidget(preview);
    auto background = card(appearance);
    auto system = toggle(background,text("跟随系统配色","Use system colors"),
                         config->isFollowSystemTheme(),&CustomSettings::setFollowSystemTheme);
    auto sliderBox = new QWidget;
    auto range = new QHBoxLayout(sliderBox);
    range->setContentsMargins(0,0,0,0);
    auto slider = new QSlider(Qt::Horizontal);
    slider->setAccessibleName(text("不透明度","Opacity"));
    slider->setRange(0,100);
    slider->setFixedWidth(146);
    slider->setValue(config->getPanelOpacity());
    auto value = new QLabel(QString::number(slider->value())+"%");
    value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    value->setFixedWidth(46);
    auto follow = new QPushButton(text("跟随任务栏","Match Dock"));
    follow->setCheckable(true);
    follow->setFocusPolicy(Qt::TabFocus);
    follow->setCursor(Qt::PointingHandCursor);
    range->addWidget(follow);
    range->addSpacing(6);
    range->addWidget(slider);
    range->addWidget(value);
    auto syncOpacity = [=] {
        QSignalBlocker guard(slider);
        follow->setChecked(config->followsDockOpacity());
        slider->setValue(config->getPanelOpacity());
        value->setText(QString::number(slider->value())+"%");
    };
    connect(follow,&QPushButton::clicked,config,&CustomSettings::setFollowDockOpacity);
    connect(slider,&QSlider::valueChanged,config,&CustomSettings::setPanelOpacity);
    connect(config,&CustomSettings::opacityChanged,this,syncOpacity);
    connect(config,&CustomSettings::settingsChanged,this,syncOpacity);
    syncOpacity();
    row(background,text("面板不透明度","Panel opacity"),sliderBox);
    auto custom = card(appearance);
    colorPicker(custom,text("背景颜色","Background"),&CustomSettings::getPanelBgColor,&CustomSettings::setPanelBgColor);
    colorPicker(custom,text("文字颜色","Text"),&CustomSettings::getActiveFontColor,&CustomSettings::setActiveFontColor);
    custom->parentWidget()->setDisabled(system->isChecked());
    connect(system,&QCheckBox::toggled,custom->parentWidget(),&QWidget::setDisabled);
    auto info = card(appearance);
    auto names = toggle(info,text("显示应用名称","Show application name"),
                        config->isShowAppNameInsteadIcon(),&CustomSettings::setShowAppNameInsteadIcon);
    auto mark = toggle(info,text("在应用名前显示启动器图标","Show launcher beside name"),
                       config->isShowLogoWithAppName(),&CustomSettings::setShowLogoWithAppName);
    mark->setEnabled(names->isChecked());
    connect(names,&QCheckBox::toggled,mark,&QWidget::setEnabled);
    toggle(info,text("悬停时显示全局菜单","Show global menu on hover"),
           config->isShowGlobalMenuOnHover(),&CustomSettings::setShowGlobalMenuOnHover,
           text("窗口最大化时，移入面板显示菜单。可在上方预览。","Hover over the preview to try this for maximized windows."));
    appearance->addStretch();

    auto window = page(text("窗口控制","Windows"));
    window->addWidget(new Preview);
    auto controls = card(window);
    auto visible = toggle(controls,text("最大化时显示窗口按钮","Show controls when maximized"),
                          config->isShowControlButtons(),&CustomSettings::setShowControlButtons);
    auto position = new QWidget;
    auto segments = new QHBoxLayout(position);
    segments->setContentsMargins(0,0,0,0);
    segments->setSpacing(3);
    for (bool left : {true,false}) {
        auto choice = new QPushButton(left ? text("左侧","Left") : text("右侧","Right"));
        choice->setCheckable(true);
        choice->setAutoExclusive(true);
        choice->setChecked(config->isButtonOnLeft()==left);
        choice->setFocusPolicy(Qt::TabFocus);
        segments->addWidget(choice);
        connect(choice,&QPushButton::clicked,config,[config,left]{config->setButtonOnLeft(left);});
    }
    row(controls,text("按钮位置","Button position"),position);
    auto colors = toggle(controls,text("彩色窗口按钮","Colored window buttons"),
                         config->colorControls(),&CustomSettings::setColorControls);
    connect(config,&CustomSettings::settingsChanged,colors,[=]{colors->setChecked(config->colorControls());});
    auto highlight = toggle(controls,text("悬停时突出关闭按钮","Highlight close on hover"),
                            config->isButtonHighlight(),&CustomSettings::setButtonHighlight);
    colorPicker(controls,text("关闭按钮高亮色","Close highlight"),&CustomSettings::getButtonHighLightColor,
                &CustomSettings::setButtonHighLightColor);
    auto updateControls = [=] {
        for (int i=1; i<controls->count(); ++i)
            controls->itemAt(i)->widget()->setEnabled(visible->isChecked() && (i!=4 || highlight->isChecked()));
    };
    connect(visible,&QCheckBox::toggled,this,updateControls);
    connect(highlight,&QCheckBox::toggled,this,updateControls);
    updateControls();
    auto behavior = card(window);
    toggle(behavior,text("从面板拖动最大化窗口","Drag maximized windows from panel"),
           config->isAllowDragWindowWhenMax(),&CustomSettings::setAllowDragWindowWhenMax);
    toggle(behavior,text("最大化时隐藏标题栏","Hide title bar when maximized"),
           config->isHideTitleWhenMax(),&CustomSettings::setHideTitleWhenMax,
           text("更改 KWin 全局设置，可能需要重新登录。","Changes KWin settings. You may need to sign in again."));
    toggle(behavior,text("忽略侧边任务栏","Ignore side Dock"),config->isIgnoreDock(),&CustomSettings::setIgnoreDock);
    window->addStretch();

    auto plugins = page(text("面板插件","Plugins"));
    search = new QLineEdit;
    search->setPlaceholderText(text("搜索插件名称或文件名","Search by plugin name or file"));
    search->setClearButtonEnabled(true);
    plugins->addWidget(search);
    auto note = new QLabel(text("在主屏幕加载系统 Dock 插件。部分插件需要相应的设备或服务。",
                                "Loads Dock plugins on your primary display. Some require hardware or services."));
    note->setObjectName("hint");
    note->setWordWrap(true);
    plugins->addWidget(note);
    pluginRows = card(plugins);
    plugins->addStretch();

    auto icons = page(text("自定义图标","Icons"));
    icons->addWidget(new Preview);
    auto iconRows = card(icons);
    auto picker = [=](const QString &name,auto getter,auto setter,auto reset) {
        auto tools = new QWidget;
        auto line = new QHBoxLayout(tools);
        line->setContentsMargins(0,0,0,0);
        auto select = new QPushButton(text("选择图片","Choose image"));
        auto restore = new QPushButton(text("重置","Reset"));
        auto refresh = [=] {
            const auto path = (config->*getter)();
            if (path.startsWith(":/icons/") && !path.endsWith("launcher.svg")) {
                select->setIcon({});
                select->setText(text("更换默认图标","Replace default"));
            } else {
                select->setIcon(QIcon(path));
                select->setText(text("选择图片","Choose image"));
            }
            select->setToolTip(path);
        };
        refresh();
        connect(config,&CustomSettings::settingsChanged,tools,refresh);
        connect(select,&QPushButton::clicked,tools,[=] {
            auto file = QFileDialog::getOpenFileName(tools->window(), name, QDir::homePath(),
                                                      "Images (*.svg *.png *.jpg *.jpeg *.webp)");
            if (!file.isEmpty() && !QPixmap(file).isNull()) (config->*setter)(file);
        });
        connect(restore,&QPushButton::clicked,config,reset);
        line->addWidget(select);
        line->addWidget(restore);
        row(iconRows,name,tools);
    };
    picker(text("启动器","Launcher"),&CustomSettings::getActiveDefaultAppIconPath,
           &CustomSettings::setActiveDefaultAppIconPath,&CustomSettings::resetDefaultIconPath);
    picker(text("关闭","Close"),&CustomSettings::getActiveCloseIconPath,
           &CustomSettings::setActiveCloseIconPath,&CustomSettings::resetCloseIconPath);
    picker(text("还原","Restore"),&CustomSettings::getActiveUnmaximizedIconPath,
           &CustomSettings::setActiveUnmaximizedIconPath,&CustomSettings::resetUnmaxIconPath);
    picker(text("最小化","Minimize"),&CustomSettings::getActiveMinimizedIconPath,
           &CustomSettings::setActiveMinimizedIconPath,&CustomSettings::resetMinIconPath);
    icons->addStretch();
    rail->addStretch();
    auto version = new QLabel("  DDE Top Panel   "+qApp->applicationVersion());
    version->setObjectName("hint");
    rail->addWidget(version);
    applyPalette();
    connect(qApp->styleHints(),&QStyleHints::colorSchemeChanged,this,[this,preview]{
        applyPalette();
        preview->refresh();
    });
}

void MainSettingWidget::showSettings()
{
    if (isMinimized()) showNormal();
    else show();
    raise();
    activateWindow();
}

void MainSettingWidget::setPluginMenu(QMenu *menu)
{
    while (pluginRows->count()) {
        auto entry = pluginRows->takeAt(0);
        delete entry->widget();
        delete entry;
    }
    for (auto action : menu->actions()) {
        if (!action->isCheckable()) continue;
        auto sw = new Switch;
        sw->setChecked(action->isChecked());
        connect(sw,&QCheckBox::clicked,action,&QAction::trigger);
        connect(action,&QAction::toggled,sw,&QCheckBox::setChecked);
        const auto file = QFileInfo(action->toolTip()).fileName();
        auto controls = new QWidget;
        auto layout = new QHBoxLayout(controls);
        layout->setContentsMargins(0,0,0,0);
        auto state = new QLabel;
        state->setObjectName("hint");
        layout->addWidget(state);
        layout->addWidget(sw);
        auto refresh = [action,state] {
            state->setText(action->statusTip());
            state->setVisible(action->isChecked() && !state->text().isEmpty());
        };
        connect(action,&QAction::changed,state,refresh);
        refresh();
        sw->setAccessibleName(action->text());
        auto widget = row(pluginRows,action->text(),controls,file);
        widget->setProperty("keywords",action->text()+" "+file);
    }
    auto empty = new QLabel(text("没有匹配的插件","No matching plugins"));
    empty->setAlignment(Qt::AlignCenter);
    empty->setMinimumHeight(72);
    empty->setObjectName("hint");
    pluginRows->addWidget(empty);
    auto filter = [this,empty](const QString &query) {
        bool matched = false;
        for (int i=0; i<pluginRows->count()-1; ++i) {
            auto widget = pluginRows->itemAt(i)->widget();
            const bool show = widget->property("keywords").toString().contains(query.trimmed(),Qt::CaseInsensitive);
            widget->setVisible(show);
            matched |= show;
        }
        empty->setVisible(!matched);
    };
    connect(search,&QLineEdit::textChanged,empty,filter);
    filter(search->text());
}

void MainSettingWidget::applyPalette()
{
    const bool dark = qApp->palette().window().color().lightness()<128;
    setStyleSheet(QString(R"(
        QWidget#preferences, QWidget#page, QScrollArea { background: %1; }
        QFrame#sidebar {background: %2; border-right: 1px solid %3;}
        QFrame#card {background: %4; border: 1px solid %3; border-radius: 13px;}
        QLabel, QPushButton, QLineEdit, QComboBox {color: %5; font-size: 14px;}
        QLabel {background: transparent;}
        QLabel:disabled, QPushButton:disabled {color: %6;}
        QLabel#heading {font-size: 21px; font-weight: 650;}
        QLabel#brand {font-size: 17px; font-weight: 600;}
        QLabel#hint {color: %6; font-size: 12px;}
        QPushButton, QComboBox, QLineEdit {background: %2; border: 1px solid transparent;
            padding: 6px 12px; border-radius: 8px; min-height: 18px;}
        QLineEdit {background: %4; padding: 9px 12px; border: 1px solid %3;}
        QLineEdit:focus, QPushButton:focus {border: 1px solid #528df7;}
        QPushButton:hover {background: %7;}
        QPushButton:checked {background: %7; color: %8; font-weight: 600;}
        QSlider::groove:horizontal {height: 4px; background: %3; border-radius: 2px;}
        QSlider::sub-page:horizontal {background: #2875ee; border-radius: 2px;}
        QSlider::handle:horizontal {width: 14px; margin: -5px 0; background: #2875ee; border-radius: 7px;}
    )").arg(dark?"#1a1d24":"#f6f8fc",dark?"#222631":"#edf1f7",dark?"#363b46":"#e3e8f1",
             dark?"#292e38":"#ffffff",dark?"#eef4ff":"#1c2941",dark?"#acb7cb":"#65758c",
             dark?"#253f68":"#d9e8ff",dark?"#a4ccff":"#145fd1"));
}
