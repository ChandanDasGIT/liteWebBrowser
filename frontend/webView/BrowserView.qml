import QtQuick
import QtWebEngine
import QtWebChannel

// One tab's page. It reports its address, title, icon, sound and loading state to the tab list,
// opens new tabs and sign-in pop-ups for it, hides ads the Shields name, and shows the new tab
// page while it has nothing loaded, or the settings / bookmark manager / history in their own tabs,
// and records visits in the history. A restored tab loads only when it is first shown.
WebEngineView {
    id: page
    required property int tabId
    required property url tabUrl
    required property bool tabActive
    required property bool tabMuted
    required property bool tabDeferred
    required property bool tabNewTabPage
    required property bool tabSettingsPage
    required property bool tabBookmarksPage
    required property bool tabHistoryPage
    required property bool tabPasswordsPage
    required property bool tabScriptsPage
    required property TabBarWrap tabs
    required property WebEngineProfile webProfile

    signal fullScreenToggled(bool on)

    property bool started: false

    function start() {
        if (started) return
        started = true
        if (!tabNewTabPage && !tabSettingsPage && !tabBookmarksPage && !tabHistoryPage && !tabPasswordsPage
                && !tabScriptsPage)
            url = tabUrl
    }
    // Hides this site's ads now, and the generic ones once the page is there to look at.
    function hideAds() {
        const script = logic.cosmeticScript(url)
        if (script.length > 0) runJavaScript(script, logic.scriptWorld())
    }
    function hideGenericAds() {
        hideAds()
        runJavaScript(logic.collectScript, logic.scriptWorld(), (found) => {
            if (!found) return
            const script = logic.genericScript(page.url, found[0], found[1])
            if (script.length > 0) page.runJavaScript(script, logic.scriptWorld())
        })
    }

    BrowserViewWrap {
        id: logic
        privateWindow: page.tabs.privateWindow
    }

    visible: tabActive
    profile: webProfile
    audioMuted: tabMuted

    settings.autoLoadImages: logic.autoLoadImages
    settings.javascriptCanAccessClipboard: true
    settings.javascriptCanPaste: true
    settings.fullScreenSupportEnabled: true
    settings.scrollAnimatorEnabled: true
    settings.dnsPrefetchEnabled: true
    settings.pdfViewerEnabled: true
    // "Always dark": the web engine recolours every site.
    settings.forceDarkMode: AppSettingsWrap.websiteTheme === 1

    Component.onCompleted: if (!tabDeferred) start()
    onTabDeferredChanged: if (!tabDeferred) start()

    onUrlChanged: {
        tabs.setTabUrl(tabId, url)
        hideAds()
    }
    onTitleChanged: {
        tabs.setTabTitle(tabId, title)
        logic.recordTitle(url, title)
    }
    onIconChanged: {
        tabs.setTabIcon(tabId, icon)
        logic.noteSiteIcon(url, icon)
    }
    onRecentlyAudibleChanged: tabs.setTabAudible(tabId, recentlyAudible)
    onLoadingChanged: (loadingInfo) => {
        tabs.setTabLoading(tabId, loading)
        if (loadingInfo.status === WebEngineLoadingInfo.LoadSucceededStatus) {
            hideGenericAds()
            logic.recordVisit(url, title)
            const capture = logic.passwordCaptureScript()
            if (capture.length > 0) runJavaScript(capture, logic.scriptWorld())
            const fill = logic.passwordFillScript(url)
            if (fill.length > 0) runJavaScript(fill, logic.scriptWorld())
        }
    }

    onNewWindowRequested: (request) => {
        if (logic.opensPopup(request.destination)) {
            const popup = popupWindow.createObject(null, { tabs: page.tabs, webProfile: page.profile })
            popup.place(request.requestedGeometry)
            request.openIn(popup.view)
        } else {
            tabs.openFromPage(request.requestedUrl, request.destination)
        }
    }
    onWindowCloseRequested: tabs.closeTab(tabId)
    // Pages' own console messages are for their developers; without this they go to the terminal.
    // The browser's login form watcher reports through the console too.
    onJavaScriptConsoleMessage: (level, message, lineNumber, sourceID) => {
        logic.takePasswordReport(url, message)
        gm.consoleMessage(level, message, lineNumber, sourceID)
    }

    // User scripts with @grant reach LiteWeb through this channel, from their own world.
    webChannel: gmChannel
    webChannelWorld: gm.world
    GmApiWrap {
        id: gm
        WebChannel.id: "liteweb"
        onOpenTab: (address, background) => {
            if (background) page.tabs.openInBackground(address)
            else page.tabs.newTab(address)
        }
    }
    WebChannel {
        id: gmChannel
        registeredObjects: [gm]
    }
    onFullScreenRequested: (request) => {
        request.accept()
        page.fullScreenToggled(request.toggleOn)
    }
    onContextMenuRequested: (request) => {
        request.accepted = true
        pageMenu.show(request)
    }

    Connections {
        target: page.tabs
        function onReloadRequested(id) { if (id === page.tabId) page.reload() }
    }

    // z: 1 keeps these above the surface the web engine adds to the view for the page.
    NewTabPage {
        anchors.fill: parent
        z: 1
        visible: page.tabNewTabPage
        view: page
    }

    Loader {
        anchors.fill: parent
        z: 1
        active: page.tabSettingsPage
        sourceComponent: Item {
            // Takes the clicks itself, so none reach the empty web view under it.
            MouseArea { anchors.fill: parent }
            AppSettings {
                anchors.fill: parent
                currentPage: AppSettingsWrap.pageOfUrl(page.tabUrl)
                onPageRequested: (index) => page.tabs.setTabUrl(page.tabId, AppSettingsWrap.pageUrl(index))
                onHistoryRequested: page.tabs.openHistory()
            }
        }
    }

    Loader {
        anchors.fill: parent
        z: 1
        active: page.tabBookmarksPage
        sourceComponent: Item {
            MouseArea { anchors.fill: parent }
            BookmarkManager {
                anchors.fill: parent
                tabs: page.tabs
            }
        }
    }

    Loader {
        anchors.fill: parent
        z: 1
        active: page.tabHistoryPage
        sourceComponent: Item {
            MouseArea { anchors.fill: parent }
            History {
                anchors.fill: parent
                tabs: page.tabs
            }
        }
    }

    Loader {
        anchors.fill: parent
        z: 1
        active: page.tabPasswordsPage
        sourceComponent: Item {
            MouseArea { anchors.fill: parent }
            PasswordManager { anchors.fill: parent }
        }
    }

    Loader {
        anchors.fill: parent
        z: 1
        active: page.tabScriptsPage
        sourceComponent: Item {
            MouseArea { anchors.fill: parent }
            UserScripts { anchors.fill: parent }
        }
    }

    SavePasswordBar {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        z: 2
        logic: logic
    }

    PageContextMenu {
        id: pageMenu
        view: page
        tabs: page.tabs
    }

    Component {
        id: popupWindow
        PopupWindow {}
    }
}
