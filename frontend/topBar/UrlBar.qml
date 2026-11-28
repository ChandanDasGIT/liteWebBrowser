import QtQuick
import QtQuick.Controls
import QtWebEngine

// The address field. Shows the page's address while not editing (or the tab's own address on the
// settings and bookmarks tabs); Enter loads what was typed (an address or a search, decided by
// UrlBarWrap).
// Escape puts the address back.
TextField {
    id: field
    property WebEngineView view: null
    property TabBarWrap tabs: null

    function focusField() {
        forceActiveFocus()
        selectAll()
    }
    function showPageAddress() {
        if (tabs !== null && tabs.activeInternalUrl.length > 0) text = tabs.activeInternalUrl
        else text = view !== null ? logic.displayText(view.url) : ""
    }

    UrlBarWrap { id: logic }

    implicitHeight: Theme.fieldHeight
    leftPadding: 16
    rightPadding: 16
    verticalAlignment: TextInput.AlignVCenter
    color: Theme.text
    placeholderText: qsTr("Search or enter address")
    placeholderTextColor: Theme.textMuted
    selectionColor: Theme.selectionBg
    selectedTextColor: Theme.text
    font.pixelSize: Theme.bodySize + 1
    selectByMouse: true

    background: Rectangle {
        radius: Theme.fieldRadius
        color: field.activeFocus ? Theme.fieldBgFocus : hover.hovered ? Theme.fieldBgHover : Theme.fieldBg
        border.width: field.activeFocus ? 2 : 0
        border.color: Theme.fieldBorderFocus
        HoverHandler { id: hover }
    }

    // Follow the page, but never overwrite what the user is typing.
    Connections {
        target: field.view
        function onUrlChanged() { if (!field.activeFocus) field.showPageAddress() }
    }
    Connections {
        target: field.tabs
        function onActiveInternalUrlChanged() { if (!field.activeFocus) field.showPageAddress() }
    }
    onViewChanged: showPageAddress()
    // Focusing selects the whole address (after the click that focused it has placed the cursor).
    onActiveFocusChanged: activeFocus ? Qt.callLater(selectAll) : showPageAddress()

    onAccepted: {
        const url = logic.resolve(text)
        if (tabs !== null && tabs.openInternal(url)) {
            if (view !== null) view.forceActiveFocus()
            return
        }
        if (view === null || url.toString().length === 0) return
        view.url = url
        view.forceActiveFocus()
    }
    Keys.onEscapePressed: {
        showPageAddress()
        if (view !== null) view.forceActiveFocus()
    }
}
