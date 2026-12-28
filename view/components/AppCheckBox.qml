import QtQuick
import QtQuick.Controls.Basic
import NewQTScanApp

// Галочка, нажимается вся строка
CheckBox {
    id: control

    // Пояснение мелким шрифтом под заголовком.
    property string description: ""

    readonly property int indicatorSize: 28

    padding: Theme.spacingSm
    // Место под индикатор справа, чтобы текст под него не заезжал.
    rightPadding: indicatorSize + Theme.spacingSm * 2
    implicitHeight: Math.max(Theme.touchTarget, implicitContentHeight + topPadding + bottomPadding)

    indicator: Rectangle {
        x: control.width - width - Theme.spacingSm
        y: (control.height - height) / 2
        implicitWidth: control.indicatorSize
        implicitHeight: control.indicatorSize
        radius: Theme.spacingXs
        color: control.checked ? Theme.accent : Theme.surface
        border.width: control.checked ? 0 : 1
        border.color: Theme.border
        opacity: control.enabled ? 1.0 : 0.4

        Text {
            anchors.centerIn: parent
            text: "✓"
            color: "#ffffff"
            font.pixelSize: 20
            font.bold: true
            visible: control.checked
        }
    }

    contentItem: Column {
        spacing: 2
        opacity: control.enabled ? 1.0 : 0.4

        Text {
            width: parent.width
            text: control.text
            color: Theme.textPrimary
            font.pixelSize: Theme.fontBody
            wrapMode: Text.WordWrap
        }

        Text {
            width: parent.width
            text: control.description
            color: Theme.textSecondary
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WordWrap
            visible: text.length > 0
        }
    }

    background: Rectangle {
        color: control.down ? Theme.surfaceAlt : "transparent"
        radius: Theme.radius
    }
}
