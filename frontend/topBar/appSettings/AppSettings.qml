pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Settings, shown in their own tab: pages on the left, their options on the right.
// Every change applies at once and is saved by AppSettingsWrap.
Rectangle {
    id: dialog

    // 0 Appearance, 1 Search and startup, 2 Shields, 3 Lite mode, 4 mpv, 5 Keyboard shortcuts, 6 App lock,
    // 7 History
    property int currentPage: 0
    // A page was picked in the list; the tab's address follows it.
    signal pageRequested(int page)
    signal historyRequested()

    color: Theme.panelBg

    // ---- building blocks of the pages ----
    component Heading: Text {
        Layout.fillWidth: true
        Layout.topMargin: 6
        color: Theme.text
        font.pixelSize: Theme.titleSize
        font.bold: true
    }
    component Note: Text {
        Layout.fillWidth: true
        color: Theme.textMuted
        font.pixelSize: Theme.smallSize + 1
        wrapMode: Text.WordWrap
    }
    component SwitchRow: RowLayout {
        id: row
        property string label
        property string detail
        property alias checked: toggle.checked
        signal toggled(bool checked)
        Layout.fillWidth: true
        spacing: 12
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1
            Text { Layout.fillWidth: true; text: row.label; color: Theme.text; font.pixelSize: Theme.bodySize + 1; wrapMode: Text.WordWrap }
            Text {
                Layout.fillWidth: true
                visible: row.detail.length > 0
                text: row.detail
                color: Theme.textMuted
                font.pixelSize: Theme.smallSize + 1
                wrapMode: Text.WordWrap
            }
        }
        Switch { id: toggle; onToggled: row.toggled(checked) }
    }
    component ChoiceRow: RowLayout {
        id: choice
        property string label
        property alias model: box.model
        property alias currentIndex: box.currentIndex
        signal activated(int index)
        Layout.fillWidth: true
        spacing: 12
        Text { Layout.fillWidth: true; text: choice.label; color: Theme.text; font.pixelSize: Theme.bodySize + 1 }
        ComboBox { id: box; Layout.preferredWidth: 220; onActivated: (index) => choice.activated(index) }
    }
    component FieldRow: ColumnLayout {
        id: fieldRow
        property string label
        property bool password: false
        property alias text: input.text
        property alias placeholder: input.placeholderText
        signal edited(string text)
        Layout.fillWidth: true
        spacing: 4
        Text { text: fieldRow.label; color: Theme.text; font.pixelSize: Theme.bodySize + 1 }
        TextField {
            id: input
            Layout.fillWidth: true
            selectByMouse: true
            echoMode: fieldRow.password ? TextInput.Password : TextInput.Normal
            onEditingFinished: fieldRow.edited(text)
        }
    }
    component SettingsPage: ScrollView {
        id: page
        default property alias content: column.data
        contentWidth: availableWidth
        clip: true
        ColumnLayout {
            id: column
            width: page.availableWidth - 8
            spacing: 14
        }
    }

    RowLayout {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin: 16
        anchors.bottomMargin: 16
        width: Math.min(900, parent.width - 32)
        spacing: 0

        // ---- page list ----
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 190
            color: Theme.toolbarBg
            radius: Theme.panelRadius

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 2

                Text {
                    Layout.bottomMargin: 10
                    Layout.leftMargin: 8
                    text: qsTr("Settings")
                    color: Theme.text
                    font.pixelSize: Theme.titleSize + 2
                    font.bold: true
                }
                Repeater {
                    model: [qsTr("Appearance"), qsTr("Search and startup"), qsTr("Shields"), qsTr("Lite mode"),
                            qsTr("mpv"), qsTr("Keyboard shortcuts"), qsTr("App lock"), qsTr("History")]
                    delegate: ItemDelegate {
                        required property int index
                        required property string modelData
                        Layout.fillWidth: true
                        text: modelData
                        highlighted: pages.currentIndex === index
                        onClicked: dialog.pageRequested(index)
                    }
                }
                Item { Layout.fillHeight: true }
            }
        }

        // ---- pages ----
        StackLayout {
            id: pages
            currentIndex: dialog.currentPage
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 22

            SettingsPage {
                Heading { text: qsTr("Appearance") }
                ChoiceRow {
                    label: qsTr("Theme")
                    model: [qsTr("System"), qsTr("Dark"), qsTr("Light")]
                    currentIndex: AppSettingsWrap.themeMode
                    onActivated: (index) => AppSettingsWrap.themeMode = index
                }
                ChoiceRow {
                    label: qsTr("Tabs")
                    model: [qsTr("Horizontal (above the toolbar)"), qsTr("Vertical (sidebar)")]
                    currentIndex: AppSettingsWrap.verticalTabs ? 1 : 0
                    onActivated: (index) => AppSettingsWrap.verticalTabs = index === 1
                }
                ChoiceRow {
                    label: qsTr("Websites")
                    model: [qsTr("Follow LiteWeb's theme"), qsTr("Always dark"), qsTr("As each site decides")]
                    currentIndex: AppSettingsWrap.websiteTheme
                    onActivated: (index) => AppSettingsWrap.websiteTheme = index
                }
                Note {
                    text: AppSettingsWrap.websiteTheme === 1
                          ? qsTr("Every site is recoloured dark, also sites without a dark design; some can look wrong (odd colours, faded images).")
                          : qsTr("Sites that have a dark design use it when LiteWeb is dark.")
                }
                Note {
                    visible: AppSettingsWrap.websiteThemeNeedsRestart
                    text: qsTr("Restart LiteWeb to apply this to websites.")
                    color: Theme.accent
                }
                ChoiceRow {
                    label: qsTr("Bookmarks")
                    model: [qsTr("Bar under the toolbar"), qsTr("Panel in the vertical sidebar")]
                    enabled: AppSettingsWrap.verticalTabs
                    currentIndex: AppSettingsWrap.bookmarksInSidebar ? 1 : 0
                    onActivated: (index) => AppSettingsWrap.bookmarksPlace = index
                }
                Note {
                    visible: !AppSettingsWrap.verticalTabs
                    text: qsTr("The bookmarks panel lives in the vertical tab sidebar: choose vertical tabs to use it.")
                }
                Heading { text: qsTr("Vertical tabs"); font.pixelSize: Theme.bodySize + 3 }
                SwitchRow {
                    label: qsTr("Collapsed sidebar")
                    detail: qsTr("Show only the tab icons.")
                    checked: AppSettingsWrap.verticalTabsCollapsed
                    onToggled: (checked) => AppSettingsWrap.verticalTabsCollapsed = checked
                }
                SwitchRow {
                    label: qsTr("Expand on hover")
                    detail: qsTr("A collapsed sidebar slides open over the page while the mouse rests on it.")
                    checked: AppSettingsWrap.verticalTabsHoverExpand
                    onToggled: (checked) => AppSettingsWrap.verticalTabsHoverExpand = checked
                }
                RowLayout {
                    Layout.fillWidth: true
                    Text { Layout.fillWidth: true; text: qsTr("Sidebar width"); color: Theme.text; font.pixelSize: Theme.bodySize + 1 }
                    Slider {
                        Layout.preferredWidth: 220
                        from: AppSettingsWrap.minVerticalTabsWidth
                        to: AppSettingsWrap.maxVerticalTabsWidth
                        stepSize: 10
                        value: AppSettingsWrap.verticalTabsWidth
                        onMoved: AppSettingsWrap.verticalTabsWidth = value
                    }
                }
            }

            SettingsPage {
                Heading { text: qsTr("Search and startup") }
                ChoiceRow {
                    label: qsTr("Search engine")
                    model: AppSettingsWrap.searchEngineNames
                    currentIndex: AppSettingsWrap.searchEngine
                    onActivated: (index) => AppSettingsWrap.searchEngine = index
                }
                SwitchRow {
                    label: qsTr("Reopen my tabs at start")
                    detail: qsTr("Restored tabs load only when you first open them, so starting stays light.")
                    checked: AppSettingsWrap.restoreSession
                    onToggled: (checked) => AppSettingsWrap.restoreSession = checked
                }
                SwitchRow {
                    label: qsTr("Shields totals on the new tab page")
                    checked: AppSettingsWrap.newTabStats
                    onToggled: (checked) => AppSettingsWrap.newTabStats = checked
                }
            }

            SettingsPage {
                Heading { text: qsTr("Shields") }
                SwitchRow {
                    label: qsTr("Block ads and trackers")
                    detail: qsTr("Turn Shields down for a single site with the shield in the url bar.")
                    checked: AppSettingsWrap.shieldsEnabled
                    onToggled: (checked) => AppSettingsWrap.shieldsEnabled = checked
                }
                AdblockSettings { Layout.fillWidth: true }
            }

            SettingsPage {
                Heading { text: qsTr("Lite mode") }
                Note {
                    text: qsTr("Pages load lighter with JavaScript still on, so chats and web apps keep working. "
                             + "Videos are best opened in mpv (the play button in the toolbar). "
                             + "Ctrl+Shift+L turns the last level used on and off.")
                }
                ChoiceRow {
                    label: qsTr("Level")
                    model: AppSettingsWrap.liteLevelNames
                    currentIndex: AppSettingsWrap.liteLevel
                    onActivated: (index) => AppSettingsWrap.liteLevel = index
                }

                Heading { text: qsTr("Medium"); font.pixelSize: Theme.bodySize + 3 }
                Note {
                    text: qsTr("Keeps the page's layout and styles. Animations, transitions, blur and shadows "
                             + "are always turned off; below is what else is blocked.")
                }
                SwitchRow {
                    label: qsTr("Images")
                    checked: AppSettingsWrap.liteMediumImages
                    onToggled: (checked) => AppSettingsWrap.liteMediumImages = checked
                }
                SwitchRow {
                    label: qsTr("Web fonts")
                    detail: qsTr("Sites that draw their icons with a font show words in their place.")
                    checked: AppSettingsWrap.liteMediumFonts
                    onToggled: (checked) => AppSettingsWrap.liteMediumFonts = checked
                }
                SwitchRow {
                    label: qsTr("Audio and video")
                    checked: AppSettingsWrap.liteMediumMedia
                    onToggled: (checked) => AppSettingsWrap.liteMediumMedia = checked
                }

                Heading { text: qsTr("Text only"); font.pixelSize: Theme.bodySize + 3 }
                SwitchRow {
                    label: qsTr("Images")
                    checked: AppSettingsWrap.liteBlockImages
                    onToggled: (checked) => AppSettingsWrap.liteBlockImages = checked
                }
                SwitchRow {
                    label: qsTr("Page styles")
                    detail: qsTr("The page's own CSS is replaced by a plain, readable style.")
                    checked: AppSettingsWrap.liteBlockStyles
                    onToggled: (checked) => AppSettingsWrap.liteBlockStyles = checked
                }
                SwitchRow {
                    label: qsTr("Web fonts")
                    checked: AppSettingsWrap.liteBlockFonts
                    onToggled: (checked) => AppSettingsWrap.liteBlockFonts = checked
                }
                SwitchRow {
                    label: qsTr("Audio and video")
                    checked: AppSettingsWrap.liteBlockMedia
                    onToggled: (checked) => AppSettingsWrap.liteBlockMedia = checked
                }
                Note { text: qsTr("Changes apply to pages loaded after them (reload a page to see them).") }
            }

            SettingsPage {
                Heading { text: qsTr("mpv") }
                Note {
                    text: qsTr("Video pages get a play button in the toolbar and in the right-click menu of links. "
                             + "mpv plays YouTube and other sites through yt-dlp, so both need to be installed.")
                }
                FieldRow {
                    label: qsTr("Program")
                    placeholder: "mpv"
                    text: AppSettingsWrap.mpvProgram
                    onEdited: (text) => AppSettingsWrap.mpvProgram = text
                }
                FieldRow {
                    label: qsTr("Options")
                    placeholder: "--force-window=immediate"
                    text: AppSettingsWrap.mpvArgs
                    onEdited: (text) => AppSettingsWrap.mpvArgs = text
                }
                Note { text: qsTr("For example: --ytdl-format=bestvideo[height<=1080]+bestaudio/best --fs") }
            }

            SettingsPage {
                Heading { text: qsTr("Keyboard shortcuts") }
                Repeater {
                    model: [
                        ["Ctrl+T", qsTr("New tab")], ["Ctrl+Shift+T", qsTr("Reopen closed tab")],
                        ["Ctrl+W", qsTr("Close tab")], ["Ctrl+Tab / Ctrl+Shift+Tab", qsTr("Next / previous tab")],
                        ["Ctrl+1 … Ctrl+8, Ctrl+9", qsTr("Go to tab, last tab")], ["Ctrl+L, Alt+D, F6", qsTr("Url bar")],
                        ["F5, Ctrl+R", qsTr("Reload")], ["Ctrl+Shift+R", qsTr("Reload without cache")],
                        ["Alt+Left / Alt+Right", qsTr("Back / forward")], ["Ctrl+F", qsTr("Find in page")],
                        ["Ctrl+= / Ctrl+- / Ctrl+0", qsTr("Zoom in / out / reset")], ["F11", qsTr("Full screen")],
                        ["Ctrl+Shift+L", qsTr("Lite mode")], ["Ctrl+Shift+M", qsTr("Open page in mpv")],
                        ["Ctrl+D", qsTr("Bookmark this page")], ["Ctrl+Shift+O", qsTr("Bookmarks")], ["Ctrl+Shift+B", qsTr("Show / hide the bookmarks (bar or sidebar)")],
                        ["Ctrl+H", qsTr("History")],
                        ["Ctrl+U", qsTr("View page source")], ["Ctrl+,", qsTr("Settings")], ["Ctrl+Q", qsTr("Quit")]
                    ]
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        Text { Layout.fillWidth: true; text: parent.modelData[1]; color: Theme.text; font.pixelSize: Theme.bodySize + 1 }
                        Text { text: parent.modelData[0]; color: Theme.textMuted; font.pixelSize: Theme.bodySize }
                    }
                }
            }

            SettingsPage {
                id: lockPage
                function clear() {
                    currentPassword.text = ""
                    newPassword.text = ""
                    repeatPassword.text = ""
                }
                Heading { text: qsTr("App lock") }
                Note {
                    text: qsTr("Asks for a password every time the browser starts; no page loads before it. It keeps "
                               + "people at this computer out of the browser. It does not encrypt your bookmarks, history "
                               + "or cookies on disk: anyone with access to your files can still read them.")
                }
                Text {
                    text: AppSettingsWrap.appLockOn ? qsTr("App lock is on.") : qsTr("App lock is off.")
                    color: Theme.text
                    font.pixelSize: Theme.bodySize + 1
                    font.bold: true
                }
                FieldRow {
                    id: currentPassword
                    visible: AppSettingsWrap.appLockOn
                    label: qsTr("Current password")
                    password: true
                }
                FieldRow { id: newPassword; label: qsTr("New password"); password: true }
                FieldRow { id: repeatPassword; label: qsTr("New password again"); password: true }
                RowLayout {
                    spacing: 8
                    Button {
                        text: AppSettingsWrap.appLockOn ? qsTr("Change password") : qsTr("Turn on app lock")
                        enabled: !AppSettingsWrap.appLockBusy
                        onClicked: AppSettingsWrap.setAppLock(currentPassword.text, newPassword.text, repeatPassword.text)
                    }
                    Button {
                        visible: AppSettingsWrap.appLockOn
                        text: qsTr("Turn off app lock")
                        enabled: !AppSettingsWrap.appLockBusy
                        onClicked: AppSettingsWrap.removeAppLock(currentPassword.text)
                    }
                    BusyIndicator { visible: AppSettingsWrap.appLockBusy; running: visible; implicitWidth: 24; implicitHeight: 24 }
                }
                Text {
                    id: lockMessage
                    property bool ok: true
                    Layout.fillWidth: true
                    visible: text.length > 0
                    color: ok ? Theme.text : Theme.danger
                    font.pixelSize: Theme.bodySize
                    wrapMode: Text.WordWrap
                }
                Connections {
                    target: AppSettingsWrap
                    function onAppLockDone(ok, message) {
                        lockMessage.ok = ok
                        lockMessage.text = message
                        if (ok) lockPage.clear()
                    }
                }
            }

            SettingsPage {
                Heading { text: qsTr("History") }
                ChoiceRow {
                    label: qsTr("Keep history")
                    model: [qsTr("Forever"), qsTr("1 year"), qsTr("90 days"), qsTr("30 days"), qsTr("7 days")]
                    currentIndex: AppSettingsWrap.historyAge
                    onActivated: (index) => AppSettingsWrap.historyAge = index
                }
                Note { text: qsTr("Older visits are deleted. At most the newest 50,000 visits are kept either way.") }
                Button {
                    text: qsTr("Open history (Ctrl+H)")
                    onClicked: dialog.historyRequested()
                }
            }
        }
    }
}
