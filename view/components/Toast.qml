import QtQuick
import NewQTScanApp

// Всплывающее сообщение внизу экрана
Item {
    id: control

    property int duration: 2600

    // Показать сообщение. ok=false - красная рамка.
    function show(message, ok) {
        label.text = message
        card.ok = ok === undefined ? true : ok
        control.opacity = 1
        hide.restart()
    }

    implicitHeight: card.height
    opacity: 0
    visible: opacity > 0

    Behavior on opacity {
        NumberAnimation { duration: 180 }
    }

    Timer {
        id: hide
        interval: control.duration
        onTriggered: control.opacity = 0
    }

    Rectangle {
        id: card

        property bool ok: true

        width: parent.width
        height: label.implicitHeight + Theme.spacingMd
        radius: Theme.radius
        color: Theme.surface
        border.width: 2
        border.color: ok ? Theme.success : Theme.danger

        Text {
            id: label

            anchors.fill: parent
            anchors.margins: Theme.spacingSm
            color: Theme.textPrimary
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WordWrap
            maximumLineCount: 4
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }

        // Тап по сообщению убирает его сразу.
        TapHandler {
            onTapped: control.opacity = 0
        }
    }
}
