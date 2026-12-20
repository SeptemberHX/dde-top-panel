import QtQuick
import QtQuick.Controls
import org.deepin.dtk 1.0 as D
import org.deepin.launchpad 1.0
import org.deepin.launchpad.models 1.0
import org.deepin.launchpad.windowed 1.0

ApplicationWindow {
    id: panelLauncher
    title: "Top Panel Launcher"
    width: 610
    height: 480
    flags: Qt.Tool | Qt.FramelessWindowHint
    color: Qt.rgba(palette.window.r,palette.window.g,palette.window.b,0.92)
    D.DWindow.enabled: true
    D.DWindow.windowRadius: 12
    D.DWindow.enableBlurWindow: true
    D.DWindow.enableSystemMove: false
    D.DWindow.enableSystemResize: false
    property bool opened: false

    function launchApp(desktopId) {
        DesktopIntegration.launchByDesktopId(desktopId)
        LauncherController.visible = false
    }
    function getCategoryName(section) {
        const categories = AppsModel.ddeCategories
        const names = {
            Internet: "网络", Chat: "聊天", Music: "音乐", Video: "视频",
            Graphics: "图形图像", Office: "办公", Reading: "阅读",
            Development: "开发", System: "系统管理", Game: "游戏"
        }
        const zh = Qt.locale().name.startsWith("zh")
        for (const key in names)
            if (categories[key] === Number(section)) return zh ? names[key] : key
        return zh ? "其他" : "Other"
    }
    function showContextMenu(item, model) {
        actions.desktopId = model.desktopId
        actions.popup()
    }
    Menu {
        id: actions
        property string desktopId
        MenuItem { text: Qt.locale().name.startsWith("zh") ? "打开" : "Open"; onTriggered: panelLauncher.launchApp(actions.desktopId) }
    }
    Component {
        id: searchBackground
        Rectangle {
            radius: 8
            color: Qt.rgba(panelLauncher.palette.text.r,panelLauncher.palette.text.g,
                           panelLauncher.palette.text.b,0.07)
        }
    }
    WindowedFrame {
        Component.onCompleted: {
            const edit = inputMethodSource
            if (edit && edit.background !== undefined)
                edit.background = searchBackground.createObject(edit)
        }
        anchors.fill: parent
        focus: true
    }
    onVisibleChanged: if (visible) {
        LauncherController.visible = true
        requestActivate()
    }
    onActiveChanged: {
        if (active) opened = true
        else if (opened && !actions.visible) LauncherController.visible = false
    }
    Connections {
        target: LauncherController
        function onVisibleChanged() {
            if (!LauncherController.visible) Qt.quit()
        }
        function onCurrentFrameChanged() {
            if (LauncherController.currentFrame !== "WindowedFrame") Qt.quit()
        }
    }
}
