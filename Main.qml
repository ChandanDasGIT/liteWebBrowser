pragma ComponentBehavior: Bound
import QtQuick
// Controls under a name: its own TabBar type would otherwise hide frontend/tabBar/TabBar.qml.
import QtQuick.Controls as Controls
import QtQuick.Layouts
import QtWebEngine

Controls.ApplicationWindow {
    id: window
    width: 1280
    height: 820
    minimumWidth: 640
    minimumHeight: 420
    // While the app lock asks for its password, the browser window stays closed and nothing loads.
    visible: !appLock.locked
    title: tabModel.windowTitle
    color: Theme.windowBg

    // The controls (menus, switches, fields) take their colours from the theme.
    palette.window: Theme.panelBg
    palette.windowText: Theme.text
    palette.base: Theme.fieldBg
    palette.alternateBase: Theme.toolbarBg
    palette.text: Theme.text
    palette.button: Theme.toolbarBg
    palette.buttonText: Theme.text
    palette.brightText: Theme.text
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.textOnAccent
    palette.placeholderText: Theme.textMuted
    palette.toolTipBase: Theme.panelBg
    palette.toolTipText: Theme.text
    palette.light: Theme.panelBorder
    palette.midlight: Theme.panelBorder
    palette.mid: Theme.divider
    palette.dark: Theme.windowBg
    palette.shadow: Theme.shadow

    // A private window gets both from AppMenuWrap.openPrivateWindow: its own off-the-record profile.
    property bool privateWindow: false
    property WebEngineProfile webProfile: BrowserProfileWrap.profile

    readonly property bool verticalTabs: AppSettingsWrap.verticalTabs
    property bool pageFullScreen: false
    property int visibilityBeforeFullScreen: Window.Windowed

    // The id is not "tabs": inside TabBar { tabs: ... } that name would find TabBar's own property.
    // Closing the last tab leaves a new tab page; the window and Ctrl+Q quit.
    TabBarWrap {
        id: tabModel
        privateWindow: window.privateWindow
        onLastTabClosed: window.openNewTab()
    }

    AppMenuWrap { id: zoom }

    // The web view of the active tab (the toolbar, find bar and shortcuts act on it).
    readonly property WebEngineView activeView: views.count > 0 ? views.itemAt(tabModel.activeIndex) as WebEngineView : null

    Component.onCompleted: if (!appLock.locked) tabModel.startSession()

    AppLock {
        id: appLock
        onUnlocked: tabModel.startSession()
    }

    // A private window closing (AppMenuWrap.openPrivateWindow calls it): its pop-ups go with it.
    function announceClosing() { tabModel.windowGoing() }

    function openNewTab() {
        tabModel.newTab()
        topBar.focusUrlBar()
    }
    // A page (a video) asked for full screen: hide the browser around it.
    function setPageFullScreen(on) {
        if (on === pageFullScreen) return
        if (on) visibilityBeforeFullScreen = visibility
        pageFullScreen = on
        visibility = on ? Window.FullScreen : visibilityBeforeFullScreen
    }
    // Shows or hides the bookmarks where Settings put them: the bar, or the sidebar's Bookmarks view.
    function toggleBookmarks() {
        if (AppSettingsWrap.bookmarksInSidebar) verticalBar.showingBookmarks = !verticalBar.showingBookmarks
        else AppSettingsWrap.showBookmarksBar = !AppSettingsWrap.showBookmarksBar
    }
    function toggleWindowFullScreen() {
        visibility = visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        VerticalTabBar {
            id: verticalBar
            visible: window.verticalTabs && !window.pageFullScreen
            view: window.activeView
            Layout.fillHeight: true
            Layout.preferredWidth: implicitWidth
            tabs: tabModel
            onNewTabRequested: window.openNewTab()
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            TabBar {
                visible: !window.verticalTabs && !window.pageFullScreen
                Layout.fillWidth: true
                tabs: tabModel
                onNewTabRequested: window.openNewTab()
            }

            TopBar {
                id: topBar
                visible: !window.pageFullScreen
                Layout.fillWidth: true
                view: window.activeView
                tabs: tabModel
                onNewTabRequested: window.openNewTab()
                onFindRequested: findBar.open()
                onSettingsRequested: (page) => tabModel.openSettings(page)
                onBookmarksRequested: tabModel.openBookmarks()
                onHistoryRequested: tabModel.openHistory()
                onBookmarksToggleRequested: window.toggleBookmarks()
                bookmarksShown: AppSettingsWrap.bookmarksInSidebar ? verticalBar.showingBookmarks : AppSettingsWrap.showBookmarksBar
                onPasswordsRequested: tabModel.openPasswords()
                onScriptsRequested: tabModel.openScripts()
            }

            BookmarksBar {
                visible: AppSettingsWrap.showBookmarksBar && !AppSettingsWrap.bookmarksInSidebar && !window.pageFullScreen
                Layout.fillWidth: true
                tabs: tabModel
                view: window.activeView
            }

            // One web view per tab; only the active one is shown. Hidden views keep their page.
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                Repeater {
                    id: views
                    model: tabModel
                    delegate: BrowserView {
                        anchors.fill: parent
                        tabs: tabModel
                        webProfile: window.webProfile
                        onFullScreenToggled: (on) => window.setPageFullScreen(on)
                    }
                }

                FindBar {
                    id: findBar
                    anchors.top: parent.top
                    anchors.right: parent.right
                    anchors.margins: 10
                    view: window.activeView
                }
            }
        }
    }

    Toast {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 24
    }

    // Ctrl+Shift+M works even while the toolbar's button is hidden.
    MpvButton {
        id: mpvShortcut
        visible: false
        view: window.activeView
    }

    // ---- keyboard shortcuts ----
    Shortcut { sequences: [StandardKey.AddTab]; onActivated: window.openNewTab() }
    Shortcut { sequence: "Ctrl+Shift+T"; onActivated: tabModel.reopenClosedTab() }
    Shortcut { sequence: "Ctrl+Shift+N"; onActivated: zoom.openPrivateWindow() }
    Shortcut { sequences: [StandardKey.Close]; onActivated: tabModel.closeActiveTab() }
    Shortcut { sequences: [StandardKey.NextChild, "Ctrl+PgDown"]; onActivated: tabModel.activateNext() }
    Shortcut { sequences: [StandardKey.PreviousChild, "Ctrl+PgUp"]; onActivated: tabModel.activatePrevious() }
    Instantiator {
        model: 8
        delegate: Shortcut {
            required property int index
            sequence: "Ctrl+" + (index + 1)
            onActivated: tabModel.activateIndex(index)
        }
    }
    Shortcut { sequence: "Ctrl+9"; onActivated: tabModel.activateLast() }
    Shortcut { sequences: ["Ctrl+L", "F6", "Alt+D"]; onActivated: topBar.focusUrlBar() }
    Shortcut { sequences: [StandardKey.Refresh, "Ctrl+R"]; enabled: window.activeView !== null; onActivated: window.activeView.reload() }
    Shortcut {
        sequences: ["Ctrl+Shift+R", "Shift+F5"]
        enabled: window.activeView !== null
        onActivated: window.activeView.reloadAndBypassCache()
    }
    Shortcut { sequences: [StandardKey.Back]; enabled: window.activeView !== null; onActivated: window.activeView.goBack() }
    Shortcut { sequences: [StandardKey.Forward]; enabled: window.activeView !== null; onActivated: window.activeView.goForward() }
    Shortcut { sequences: [StandardKey.Find]; onActivated: findBar.open() }
    Shortcut {
        sequences: [StandardKey.ZoomIn, "Ctrl+="]
        enabled: window.activeView !== null
        onActivated: window.activeView.zoomFactor = zoom.zoomIn(window.activeView.zoomFactor)
    }
    Shortcut {
        sequences: [StandardKey.ZoomOut]
        enabled: window.activeView !== null
        onActivated: window.activeView.zoomFactor = zoom.zoomOut(window.activeView.zoomFactor)
    }
    Shortcut { sequence: "Ctrl+0"; enabled: window.activeView !== null; onActivated: window.activeView.zoomFactor = 1.0 }
    Shortcut { sequence: "F11"; onActivated: window.toggleWindowFullScreen() }
    Shortcut {
        sequence: "Escape"
        enabled: window.pageFullScreen && window.activeView !== null
        onActivated: window.activeView.triggerWebAction(WebEngineView.ExitFullScreen)
    }
    Shortcut {
        sequence: "Ctrl+Shift+L"
        onActivated: {
            AppSettingsWrap.toggleLite()
            if (window.activeView !== null) window.activeView.reload()
        }
    }
    Shortcut { sequence: "Ctrl+Shift+M"; onActivated: mpvShortcut.openActivePage() }
    Shortcut {
        sequence: "Ctrl+U"
        enabled: window.activeView !== null
        onActivated: window.activeView.triggerWebAction(WebEngineView.ViewSource)
    }
    Shortcut { sequence: "Ctrl+,"; onActivated: tabModel.openSettings(0) }
    Shortcut { sequence: "Ctrl+D"; onActivated: topBar.toggleBookmark() }
    Shortcut { sequence: "Ctrl+Shift+O"; onActivated: tabModel.openBookmarks() }
    Shortcut { sequence: "Ctrl+H"; onActivated: tabModel.openHistory() }
    Shortcut { sequence: "Ctrl+Shift+B"; onActivated: window.toggleBookmarks() }
    Shortcut { sequences: [StandardKey.Quit, "Ctrl+Q"]; onActivated: Qt.quit() }
}
