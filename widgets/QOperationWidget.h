#ifndef DDE_TOP_PANEL_QOPERATIONWIDGET_H
#define DDE_TOP_PANEL_QOPERATIONWIDGET_H

#include <QWidget>
class CustomSettings;
class QPropertyAnimation;
class QToolButton;

class QOperationWidget : public QWidget {
    Q_OBJECT
public:
    explicit QOperationWidget(bool leftSide, QWidget *parent = nullptr);
    void applyCustomSettings(const CustomSettings &settings);
    void hideWithAnimation();
    void showWithAnimation();

signals:
    void closeButtonClicked();
    void minButtonClicked();
    void maxButtonClicked();
    void animationFinished();

private:
    void animateWidth(int target);
    QToolButton *closeButton;
    QToolButton *minButton;
    QToolButton *maxButton;
    QPropertyAnimation *animation;
    int expandedWidth;
};
#endif
