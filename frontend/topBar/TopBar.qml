import QtQuick
import QtQuick.Layouts
import QtWebEngine

// The toolbar: back / forward / reload, the url bar with the bookmark star and the Shields button
// at its right end, then lite mode, open in mpv (on video pages) and the main menu.
Rectangle {
    id: bar
    property WebEngineView view: null
    required property TabBarWrap tabs

    signal newTabRequested()
    signal findRequested()
    signal settingsRequested(int page)
    signal bookmarksRequested()
    signal historyRequested()
    signal bookmarksToggleRequested()
    // Whether the bookmarks (bar, or the sidebar's Bookmarks view) show, for the menu's tick.
    property bool bookmarksShown: false
    signal passwordsRequested()
    signal scriptsRequested()

    function focusUrlBar() { urlBar.focusField() }
    function openMenu() { appMenu.open() }
    function toggleBookmark() { star.toggle() }

    implicitHeight: Theme.toolbarHeight
    color: Theme.toolbarBg

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 6
        anchors.rightMargin: 8
        spacing: 4

        Rectangle {
            visible: bar.tabs.privateWindow
            Layout.leftMargin: 2
            implicitWidth: privateLabel.implicitWidth + 16
            implicitHeight: privateLabel.implicitHeight + 8
            radius: height / 2
            color: Theme.accentSoft
            Text {
                id: privateLabel
                anchors.centerIn: parent
                text: qsTr("Private")
                color: Theme.accent
                font.pixelSize: Theme.smallSize + 1
                font.bold: true
            }
        }

        NavigationButtons {
            view: bar.view
        }

        Item {
            Layout.fillWidth: true
            Layout.leftMargin: 4
            Layout.rightMargin: 4
            implicitHeight: Theme.fieldHeight

            UrlBar {
                id: urlBar
                anchors.fill: parent
                rightPadding: shield.width + (star.visible ? star.width + 2 : 0) + 12
                view: bar.view
                tabs: bar.tabs
            }
            BookmarkButton {
                id: star
                anchors.right: shield.left
                anchors.rightMargin: 2
                anchors.verticalCenter: parent.verticalCenter
                view: bar.view
            }
            ShieldButton {
                id: shield
                anchors.right: parent.right
                anchors.rightMargin: 4
                anchors.verticalCenter: parent.verticalCenter
                view: bar.view
                onSettingsRequested: bar.settingsRequested(2)
            }
        }

        LiteModeToggle {
            view: bar.view
            onSettingsRequested: bar.settingsRequested(3)
        }

        MpvButton {
            view: bar.view
        }

        AppMenu {
            id: appMenu
            view: bar.view
            tabs: bar.tabs
            onNewTabRequested: bar.newTabRequested()
            onFindRequested: bar.findRequested()
            onSettingsRequested: bar.settingsRequested(0)
            onBookmarksRequested: bar.bookmarksRequested()
            onHistoryRequested: bar.historyRequested()
            onBookmarksToggleRequested: bar.bookmarksToggleRequested()
            bookmarksShown: bar.bookmarksShown
            onPasswordsRequested: bar.passwordsRequested()
            onScriptsRequested: bar.scriptsRequested()
            onBookmarkPageRequested: star.toggle()
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Theme.divider
    }
}
