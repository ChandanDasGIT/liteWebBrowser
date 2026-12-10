import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtWebEngine

// The main menu, behind the three-dot button at the right end of the toolbar.
IconButton {
    id: button
    property WebEngineView view: null
    required property TabBarWrap tabs

    signal newTabRequested()
    signal findRequested()
    signal settingsRequested()
    signal bookmarksRequested()
    signal bookmarkPageRequested()
    signal historyRequested()
    signal bookmarksToggleRequested()
    property bool bookmarksShown: false
    signal passwordsRequested()
    signal scriptsRequested()

    function open() { menu.popup(button, button.width - menu.width, button.height + 4) }
    function zoomIn() { if (view !== null) view.zoomFactor = logic.zoomIn(view.zoomFactor) }
    function zoomOut() { if (view !== null) view.zoomFactor = logic.zoomOut(view.zoomFactor) }
    function zoomReset() { if (view !== null) view.zoomFactor = 1.0 }

    glyph: Icons.menu
    glyphSize: 20
    tooltip: qsTr("Menu")
    onClicked: open()

    AppMenuWrap { id: logic }

    ThemedMenu {
        id: menu
        width: 270

        MenuEntry { text: qsTr("New tab"); hint: "Ctrl+T"; onTriggered: button.newTabRequested() }
        MenuEntry { text: qsTr("New private window"); hint: "Ctrl+Shift+N"; onTriggered: logic.openPrivateWindow() }
        MenuEntry {
            text: qsTr("Reopen closed tab")
            hint: "Ctrl+Shift+T"
            enabled: button.tabs.canReopen
            onTriggered: button.tabs.reopenClosedTab()
        }
        MenuSeparator {}
        MenuEntry { text: qsTr("Bookmark this page"); hint: "Ctrl+D"; onTriggered: button.bookmarkPageRequested() }
        MenuEntry { text: qsTr("Bookmarks"); hint: "Ctrl+Shift+O"; onTriggered: button.bookmarksRequested() }
        MenuEntry {
            text: AppSettingsWrap.bookmarksInSidebar ? qsTr("Show bookmarks in the sidebar") : qsTr("Show bookmarks bar")
            hint: "Ctrl+Shift+B"
            checkable: true
            checked: button.bookmarksShown
            // Clicking flips "checked" by itself; tie it back to the real state.
            onTriggered: {
                button.bookmarksToggleRequested()
                checked = Qt.binding(() => button.bookmarksShown)
            }
        }
        MenuEntry { text: qsTr("History"); hint: "Ctrl+H"; onTriggered: button.historyRequested() }
        MenuEntry { text: qsTr("Passwords"); onTriggered: button.passwordsRequested() }
        MenuEntry { text: qsTr("User scripts"); onTriggered: button.scriptsRequested() }
        MenuSeparator {}

        // Zoom: − 100% + ; clicking the buttons keeps the menu open.
        Item {
            width: menu.width
            height: 38
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 8
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Zoom")
                    color: Theme.text
                    font.pixelSize: Theme.bodySize
                }
                IconButton { size: 28; glyph: Icons.minus; tooltip: "Ctrl+-"; onClicked: button.zoomOut() }
                Text {
                    Layout.preferredWidth: 48
                    horizontalAlignment: Text.AlignHCenter
                    text: button.view !== null ? logic.zoomText(button.view.zoomFactor) : "100%"
                    color: Theme.text
                    font.pixelSize: Theme.bodySize
                    TapHandler { onTapped: button.zoomReset() }
                }
                IconButton { size: 28; glyph: Icons.plus; tooltip: "Ctrl+="; onClicked: button.zoomIn() }
            }
        }
        MenuSeparator {}

        MenuEntry { text: qsTr("Find in page…"); hint: "Ctrl+F"; onTriggered: button.findRequested() }
        MenuEntry {
            text: qsTr("Lite mode")
            hint: "Ctrl+Shift+L"
            checkable: true
            checked: AppSettingsWrap.liteMode
            onTriggered: {
                AppSettingsWrap.toggleLite()
                if (button.view !== null) button.view.reload()
            }
        }
        MenuEntry {
            text: qsTr("Vertical tabs")
            checkable: true
            checked: AppSettingsWrap.verticalTabs
            onTriggered: AppSettingsWrap.verticalTabs = !AppSettingsWrap.verticalTabs
        }
        MenuSeparator {}
        MenuEntry {
            text: qsTr("View page source")
            hint: "Ctrl+U"
            enabled: button.view !== null
            onTriggered: button.view.triggerWebAction(WebEngineView.ViewSource)
        }
        MenuEntry { text: qsTr("Settings"); hint: "Ctrl+,"; onTriggered: button.settingsRequested() }
        MenuSeparator {}
        MenuEntry { text: qsTr("Quit"); hint: "Ctrl+Q"; onTriggered: Qt.quit() }
    }
}
