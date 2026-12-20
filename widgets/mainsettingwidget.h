#pragma once

#include <QWidget>

class QMenu;
class QVBoxLayout;
class QLineEdit;

class MainSettingWidget : public QWidget
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.deepin.TopPanel")
public:
    explicit MainSettingWidget(QWidget *parent = nullptr);
    void setPluginMenu(QMenu *menu);
public slots:
    Q_SCRIPTABLE void showSettings();
private:
    void applyPalette();
    QVBoxLayout *pluginRows;
    QLineEdit *search;
};
