# DDE Top Panel

## Deepin 25 / Qt 6 (X11)

The Qt 6 panel uses KF6 for X11 window management. Each enabled Dock plugin
runs in its own Qt 6 helper. The helper loads the installed shared object and
embeds the plugin's widget in the primary panel. Leave the system Dock running.

Right-click an empty part of the panel and open **Plugins** to toggle an item.
The default selection is network, volume, notifications and date/time.
The list comes from Qt plugin metadata under `/usr/lib/dde-dock/plugins` and
its `system-trays` subdirectory. Selection is stored under `dock/plugins` in
`~/.config/dde-top-panel/top-panel.conf`. A listed plugin may require hardware,
a service or a shell interface that is unavailable. The volume popup groups
the official quick widgets for network, theme, search, do-not-disturb, screenshot,
recording, clipboard, system monitor, brightness and sound. Their order matches
the tested Deepin 25 layout. Changes to the Dock's card order are not synced.
The Dock owns the screenshot and recording status services.

The panel follows the system opacity by default. Adjust the slider in Appearance
to override it, or select **Match Dock** to resume tracking. Existing custom
values other than the legacy 80% default are preserved. Popup backgrounds
track the system opacity separately. Starting the panel again opens Settings.

The launcher loads the official dde-apps model and windowed launchpad under
the top-left icon. It offers a limited context menu and leaves fullscreen
and shutdown actions to the system Dock. If loading fails, it requests the
system launcher via D-Bus.

### Desktop icons

The DEB installs a desktop-edge plugin for Deepin 25. Sign out and back in
after installation so the desktop loads it. The plugin reserves the top
28 logical pixels while the panel owns its session bus name. It uses the
Dock-adjusted area on each screen and restores it when the panel exits.
Running the panel from the build tree alone does not install this plugin.

### Global menus

Start `dde-globalmenu-service` in your desktop session. Applications that
export a D-Bus menu through the AppMenu registrar or X11 properties can show
their menus in the panel. Some applications need to be reopened after the
service starts. Windows without an exported menu keep their title.
In Appearance, enable **Show global menu on hover** to swap the title for
the menu when the pointer enters the panel above a maximized window.
Non-maximized windows show available menus immediately.

### Build on Deepin 25

```sh
sudo apt install build-essential cmake ninja-build pkg-config qt6-base-dev \
    qt6-svg-dev qt6-declarative-dev qt6-l10n-tools libkf6windowsystem-dev libdtk6widget-dev \
    libdtk6gui-dev libdtk6core-dev dde-tray-loader-dev libdde-shell-dev dde-file-manager-dev libxcb1-dev libx11-dev
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build/release -j4
(cd build/release && cpack -G DEB)
```

### Regression tests

On a Deepin installation with the date/time plugin installed, use an isolated
configuration and a dummy plugin helper to test rapid toggles and opacity.
The menu test runs with a private session bus and its own exporter.

```sh
cmake -S . -B build/release -DPANEL_BUILD_TESTS=ON
cmake --build build/release --target panel-regression menu-regression
ctest --test-dir build/release --output-on-failure
```

### Desktop smoke test

1. Start the panel in X11 and verify that maximized windows stop below the bar.
2. Open the calendar, volume and network applets. Close each with Escape.
3. Disable and enable the clock from the Plugins menu. Check that the other
   three plugin processes remain running.
4. Restart the panel and verify that the selection is retained.
5. Check the first row of desktop icons at 2× scale. Toggle the panel and
   verify the icon area moves by 56 physical pixels, the wallpaper stays
   fixed and the bottom edge stays above the Dock. Switch workspaces and
   verify the top margin remains the same.

## Legacy Deepin V20 / Qt 5 documentation

The following instructions and screenshots describe the original Qt 5 build.

[!["Buy Me A Coffee"](https://www.buymeacoffee.com/assets/img/custom_images/orange_img.png)](https://www.buymeacoffee.com/septemberhx)

【中文请看】：[Deepin 论坛](https://bbs.deepin.org/forum.php?mod=viewthread&tid=195128&extra=)
【全局菜单基本原理请看】：[Github WIKI](https://github.com/SeptemberHX/dde-top-panel/wiki/Linux-%E4%B8%8A%E7%9A%84%E5%85%A8%E5%B1%80%E8%8F%9C%E5%8D%95%E5%8E%9F%E7%90%86)

Top panel for deepin desktop environment v20.

This is a modification of dde-dock for top panel. Comparing to dde-dock, it:
* remove the launcher, show desktop, multi tasking, and application icons
* full support for dde-dock plugins and tray
* remove lots of unnecessary things so it is just a top panel. It is fixed to the top of the screen, and there is no way to change that.
* separate plugin config gsetting path `/com/deepin/dde/toppanel`
* different plugin directories: `/usr/lib/dde-top-panel/plugins` and `~/.local/lib/dde-top-panel/plugins`

| Plugin | Description |
| ------ | ------      |
| [dde-istate-menus](https://github.com/SeptemberHX/dde-istate-menus) | Plugin for showing CPU/RAM/MEM/Time |
| [dde-smart-dir](https://github.com/SeptemberHX/dde-smart-dir) | Plugin for listing files ordered by last modification time in watched folders |
| [dde-mpris2](https://github.com/SeptemberHX/dde-mpris2-plugin) | Plugin for controlling music player and show lyric |

## Features

* global menu support (with dde-globalmenu-service)
* show window title on top panel
* show title buttons on top panel when current window maximized
* double-clicking on empty area on top panel will maximize current window
* dragging and moving current maximized window by dragging empty area of top panel
* remove the window title bar when maximized
* support multi monitors
* personal customization

Know issues:
* panels on **non-primary monitors** only have the window title function. The plugins can not work on them. `It is not an issue` because the `QPluginLoader` can only create one instance from one plugin file. So the panel cannot create as many plugin widgets as the panels. Still trying to add the plugin back to all panels
* Shortcuts of the global menu not work

## Screenshot

![](./screenshots/toppanel1.png)
![](./screenshots/toppanel2.png)

![](./screenshots/demo.gif)

![](./screenshots/globalmenu.gif)

<img src="./screenshots/settings.png" width="400px" />

## How to run

### For Deepin V20

1. download deb package from releases and install the deb package. you can enable the auto-start in the launcher
2. for removing the title bar of maximized windows, you can enable this feature in the settings by right clicking
3. If you want to use plugins on top panel, just copy the plugin files to `~/.local/lib/dde-top-panel/plugins`. For example, if you want to get tray icons on top panel, just `cp /usr/lib/dde-dock/plugins/libtray.so ~/.local/lib/dde-top-panel/plugins`
4. If you want to enable the global menu, please install [dde-globalmenu-service](https://github.com/SeptemberHX/dde-globalmenu-service.git)

### For Other distributions

I only have deepin v20 installed on my computer, and I cannot compile it for other distributions. So it needs to be built from source.

Dependency: `Qt5Widgets, Qt5Concurrent, Qt5X11Extras, Qt5DBus, Qt5Svg, DtkWidget, DtkCMake, KF5WindowSystem, XCB_EWMH, DFrameworkDBus, QGSettings, DtkGUI`

```shell
sudo apt install git cmake g++ qtbase5-dev libqt5x11extras5-dev libqt5svg5-dev libdtkwidget-dev libdframeworkdbus-dev libgsettings-qt-dev qttools5-dev libkf5windowsystem-dev libxcb-ewmh-dev
git clone https://github.com/SeptemberHX/dde-top-panel.git
cd dde-top-panel
mkdir build
cd build
cmake ..
make -j8 package
```
Then a deb package will be generated.

## For tray icons of wine applications

Due to the logical of tray plugins, only one tray widget can hold the wine trays (You can click the icon and it will response to the click).

The main code of wine trays is in `plugins/tray/xembedtraywidget`. Generally, it wraps the raw wine trays with a new widget and embeds it to the tray, then it operates on the new widget. The problem is every tray widget will create a new container widget for each wine trays, and the tray widgets launched before can't the window id of the new container widget.

Just move `libtray.so` from `/usr/lib/dde-dock/plugins/libtray.so` to `~/.local/lib/dde-top-panel/plugins/`. Then there will be no tray icons on dock.

------

<div>Icons made by <a href="https://www.flaticon.com/authors/freepik" title="Freepik">Freepik</a> from <a href="https://www.flaticon.com/" title="Flaticon">www.flaticon.com</a></div>
