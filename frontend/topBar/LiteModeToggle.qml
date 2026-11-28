import QtQuick
import QtQuick.Controls
import QtWebEngine

// The lite mode button. Its menu picks the level:
//   Medium     keeps the layout, turns off heavy effects (and media, or what Settings chooses)
//   Text only  plain readable text, no images, styles, fonts or media
// JavaScript keeps working at every level. Changing the level reloads the page.
IconButton {
    id: button
    property WebEngineView view: null
    signal settingsRequested()

    function pick(level) {
        if (logic.level === level) return
        logic.level = level
        if (view !== null) view.reload()
    }

    active: logic.active
    tooltip: logic.summary + " (Ctrl+Shift+L)"
    onClicked: menu.popup(button, button.width - menu.width, button.height + 4)

    LiteModeToggleWrap { id: logic }
    // The level entries are exclusive, so picking the level already on keeps its check.
    ButtonGroup { id: levels }

    LiteIcon {
        size: 18
        filled: logic.level === 2
        color: logic.active ? Theme.accent : Theme.text
    }

    ThemedMenu {
        id: menu
        width: 250

        MenuEntry {
            text: qsTr("Off")
            ButtonGroup.group: levels
            checkable: true
            checked: logic.level === 0
            onTriggered: button.pick(0)
        }
        MenuEntry {
            text: qsTr("Medium: keep the layout")
            ButtonGroup.group: levels
            checkable: true
            checked: logic.level === 1
            onTriggered: button.pick(1)
        }
        MenuEntry {
            text: qsTr("Text only")
            ButtonGroup.group: levels
            checkable: true
            checked: logic.level === 2
            onTriggered: button.pick(2)
        }
        MenuSeparator {}
        MenuEntry { text: qsTr("Lite mode settings…"); onTriggered: button.settingsRequested() }
    }
}
