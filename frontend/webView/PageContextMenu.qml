import QtQuick
import QtQuick.Controls
import QtWebEngine

// The right-click menu of a page. It shows what applies to the spot clicked: a link, an image,
// a video, selected text, a text field, or the page itself.
ThemedMenu {
    id: pageMenu
    required property WebEngineView view
    required property TabBarWrap tabs

    // What was under the mouse (copied, since the request belongs to the view).
    property url linkUrl
    property url mediaUrl
    property int mediaType: ContextMenuRequest.MediaTypeNone
    property string selectedText: ""
    property bool editable: false

    readonly property bool onLink: linkUrl.toString().length > 0
    readonly property bool onImage: mediaType === ContextMenuRequest.MediaTypeImage
    readonly property bool onVideo: mediaType === ContextMenuRequest.MediaTypeVideo || mediaType === ContextMenuRequest.MediaTypeAudio
    readonly property bool hasSelection: selectedText.length > 0
    readonly property bool onPage: !onLink && !onImage && !onVideo && !hasSelection && !editable

    function show(request) {
        linkUrl = request.linkUrl
        mediaUrl = request.mediaUrl
        mediaType = request.mediaType
        selectedText = request.selectedText
        editable = request.isContentEditable
        popup()
    }
    function act(action) { view.triggerWebAction(action) }

    UrlBarWrap { id: urlLogic }
    MpvButtonWrap { id: mpv }

    // ---- link ----
    MenuEntry { visible: pageMenu.onLink; text: qsTr("Open link in new tab"); onTriggered: pageMenu.tabs.openInBackground(pageMenu.linkUrl) }
    MenuEntry {
        visible: pageMenu.onLink && mpv.isVideoUrl(pageMenu.linkUrl)
        text: qsTr("Open link in mpv")
        onTriggered: mpv.open(pageMenu.linkUrl)
    }
    MenuEntry { visible: pageMenu.onLink; text: qsTr("Copy link address"); onTriggered: pageMenu.act(WebEngineView.CopyLinkToClipboard) }
    MenuEntry { visible: pageMenu.onLink; text: qsTr("Save link as…"); onTriggered: pageMenu.act(WebEngineView.DownloadLinkToDisk) }
    MenuSeparator { visible: pageMenu.onLink; height: visible ? implicitHeight : 0 }

    // ---- image ----
    MenuEntry { visible: pageMenu.onImage; text: qsTr("Open image in new tab"); onTriggered: pageMenu.tabs.openInBackground(pageMenu.mediaUrl) }
    MenuEntry { visible: pageMenu.onImage; text: qsTr("Copy image"); onTriggered: pageMenu.act(WebEngineView.CopyImageToClipboard) }
    MenuEntry { visible: pageMenu.onImage; text: qsTr("Copy image address"); onTriggered: pageMenu.act(WebEngineView.CopyImageUrlToClipboard) }
    MenuEntry { visible: pageMenu.onImage; text: qsTr("Save image as…"); onTriggered: pageMenu.act(WebEngineView.DownloadImageToDisk) }
    MenuSeparator { visible: pageMenu.onImage; height: visible ? implicitHeight : 0 }

    // ---- video / audio ----
    MenuEntry { visible: pageMenu.onVideo; text: qsTr("Open in mpv"); onTriggered: mpv.open(pageMenu.mediaUrl) }
    MenuEntry { visible: pageMenu.onVideo; text: qsTr("Save media as…"); onTriggered: pageMenu.act(WebEngineView.DownloadMediaToDisk) }
    MenuSeparator { visible: pageMenu.onVideo; height: visible ? implicitHeight : 0 }

    // ---- selected text ----
    MenuEntry { visible: pageMenu.hasSelection && !pageMenu.editable; text: qsTr("Copy"); hint: "Ctrl+C"; onTriggered: pageMenu.act(WebEngineView.Copy) }
    MenuEntry {
        visible: pageMenu.hasSelection
        text: urlLogic.searchLabel(pageMenu.selectedText)
        onTriggered: pageMenu.tabs.newTab(urlLogic.searchUrl(pageMenu.selectedText))
    }

    // ---- text field ----
    MenuEntry { visible: pageMenu.editable; text: qsTr("Undo"); hint: "Ctrl+Z"; onTriggered: pageMenu.act(WebEngineView.Undo) }
    MenuEntry { visible: pageMenu.editable; text: qsTr("Redo"); hint: "Ctrl+Shift+Z"; onTriggered: pageMenu.act(WebEngineView.Redo) }
    MenuSeparator { visible: pageMenu.editable; height: visible ? implicitHeight : 0 }
    MenuEntry { visible: pageMenu.editable; text: qsTr("Cut"); hint: "Ctrl+X"; onTriggered: pageMenu.act(WebEngineView.Cut) }
    MenuEntry { visible: pageMenu.editable; text: qsTr("Copy"); hint: "Ctrl+C"; onTriggered: pageMenu.act(WebEngineView.Copy) }
    MenuEntry { visible: pageMenu.editable; text: qsTr("Paste"); hint: "Ctrl+V"; onTriggered: pageMenu.act(WebEngineView.Paste) }
    MenuEntry { visible: pageMenu.editable; text: qsTr("Paste as plain text"); hint: "Ctrl+Shift+V"; onTriggered: pageMenu.act(WebEngineView.PasteAndMatchStyle) }
    MenuEntry { visible: pageMenu.editable; text: qsTr("Select all"); hint: "Ctrl+A"; onTriggered: pageMenu.act(WebEngineView.SelectAll) }

    // ---- the page ----
    MenuEntry { visible: pageMenu.onPage; text: qsTr("Back"); hint: "Alt+Left"; enabled: pageMenu.view.canGoBack; onTriggered: pageMenu.view.goBack() }
    MenuEntry { visible: pageMenu.onPage; text: qsTr("Forward"); hint: "Alt+Right"; enabled: pageMenu.view.canGoForward; onTriggered: pageMenu.view.goForward() }
    MenuEntry { visible: pageMenu.onPage; text: qsTr("Reload"); hint: "F5"; onTriggered: pageMenu.view.reload() }
    MenuSeparator { visible: pageMenu.onPage; height: visible ? implicitHeight : 0 }
    MenuEntry {
        visible: pageMenu.onPage && mpv.isVideoUrl(pageMenu.view.url)
        text: qsTr("Open page in mpv")
        onTriggered: {
            pageMenu.view.runJavaScript(mpv.pauseMediaScript)
            mpv.open(pageMenu.view.url)
        }
    }
    MenuEntry { visible: pageMenu.onPage; text: qsTr("Save page as…"); onTriggered: pageMenu.act(WebEngineView.SavePage) }
    MenuEntry { visible: pageMenu.onPage; text: qsTr("View page source"); hint: "Ctrl+U"; onTriggered: pageMenu.act(WebEngineView.ViewSource) }
}
