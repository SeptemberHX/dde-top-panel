//
// Created by septemberhx on 2020/5/26.
//

#ifndef DDE_TOP_PANEL_ACTIVEWINDOWCONTROLWIDGET_H
#define DDE_TOP_PANEL_ACTIVEWINDOWCONTROLWIDGET_H

#include <QWidget>
#include <QStack>
#include <QLabel>
#include <QHBoxLayout>
#include <QToolButton>
#include <QTimer>
#include <KX11Extras>
#include <QMenuBar>
#include "../appmenu/appmenumodel.h"

#include "../frame/util/CustomSettings.h"
#include "QOperationWidget.h"




class ActiveWindowControlWidget : public QWidget {

    Q_OBJECT

public:
    explicit ActiveWindowControlWidget(QWidget *parent = 0);


signals:
    void hideOperationButtons();
    void showOperationButtons();

public slots:
    void activeWindowInfoChanged();
    void maximizeWindow();
    void applyCustomSettings(const CustomSettings& settings);
    void maxButtonClicked();
    void minButtonClicked();
    void closeButtonClicked();

protected:
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    bool event(QEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    void setButtonsVisible(bool visible);
    int currScreenNum();
    void updateMenu();
    void refreshMenuVisibility();
    void windowChanged(WId, NET::Properties, NET::Properties2);

    QHBoxLayout *m_layout;
    QLabel *m_winTitleLabel;

    QStack<int> activeIdStack;
    int currActiveWinId = -1;

    QOperationWidget *m_buttonWidget;

    QLabel *m_iconLabel;
    QLabel *m_appNameLabel;
    QMenuBar *m_menuWidget;
    AppMenuModel *m_appMenuModel;
    bool mouseClicked;
    QTimer *m_fixTimer;
};


#endif //DDE_TOP_PANEL_ACTIVEWINDOWCONTROLWIDGET_H
