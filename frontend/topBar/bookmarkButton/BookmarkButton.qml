import QtQuick
import QtWebEngine

// The star at the right end of the url bar (also Ctrl+D): opens the box that asks for the bookmark's
// name and folder, or changes / removes the page's bookmark. Hidden on pages that cannot be
// bookmarked (new tab, the browser's own pages).
IconButton {
    id: button
    property WebEngineView view: null

    function toggle() { if (logic.canBookmark && view !== null) popup.show(view.title) }

    size: 28
    visible: logic.canBookmark
    glyph: logic.bookmarked ? Icons.starFilled : Icons.star
    glyphSize: 18
    glyphColor: logic.bookmarked ? Theme.accent : Theme.text
    tooltip: logic.bookmarked ? qsTr("Edit bookmark (Ctrl+D)") : qsTr("Bookmark this page (Ctrl+D)")
    onClicked: toggle()

    BookmarkButtonWrap {
        id: logic
        pageUrl: button.view !== null ? button.view.url : ""
    }

    BookmarkPopup {
        id: popup
        logic: logic
        y: button.height + 6
        x: button.width - width
    }
}
