import QtQuick
import QtWebEngine

// The shield at the right end of the url bar: lit while Shields are up for the site, with the
// number of ads and trackers blocked on this page. Click for the Shields panel.
IconButton {
    id: button
    property WebEngineView view: null
    signal settingsRequested()

    size: 28
    tooltip: shieldLogic.webPage ? (shieldLogic.shieldsUp ? qsTr("Shields are up for %1").arg(shieldLogic.site)
                                              : qsTr("Shields are down for %1").arg(shieldLogic.site))
                           : qsTr("Shields")
    onClicked: panel.open()

    ShieldButtonWrap {
        id: shieldLogic
        pageUrl: button.view !== null ? button.view.url : ""
    }

    ShieldIcon {
        size: 18
        filled: shieldLogic.shieldsUp
        color: shieldLogic.shieldsUp ? Theme.shieldUp : Theme.shieldDown
    }

    // The blocked count, on the shield's lower right. An overlay, so the shield stays centred.
    overlay: Rectangle {
        visible: shieldLogic.badgeText.length > 0
        x: button.width - width + 2
        y: button.height - height + 1
        width: Math.max(15, badge.implicitWidth + 6)
        height: 14
        radius: 7
        color: Theme.badgeBg
        Text {
            id: badge
            anchors.centerIn: parent
            text: shieldLogic.badgeText
            color: Theme.textOnAccent
            font.pixelSize: 9
            font.bold: true
        }
    }

    ShieldPanel {
        id: panel
        x: button.width - width
        y: button.height + 8
        logic: shieldLogic
        onShieldsToggled: if (button.view !== null) button.view.reload()
        onSettingsRequested: button.settingsRequested()
    }
}
