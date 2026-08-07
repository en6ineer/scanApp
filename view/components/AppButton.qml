import QtQuick
import QtQuick.Controls.Basic
import NewQTScanApp

// Кнопка с крупной тач-зоной под ТСД.
Button {
    id: control

    // flat уже есть у Button: true => контурная кнопка, false => заливка accentColor.
    property color accentColor: Theme.accent

    implicitHeight: Theme.touchTarget
    leftPadding: Theme.spacingMd
    rightPadding: Theme.spacingMd
    font.pixelSize: Theme.fontBody
    font.bold: true

    contentItem: Text {
        text: control.text
        font: control.font
        color: control.flat ? control.accentColor : "#ffffff"
        opacity: control.enabled ? 1.0 : 0.4
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        radius: Theme.radius
        color: control.flat
               ? (control.down ? Theme.surfaceAlt : "transparent")
               : Qt.darker(control.accentColor, control.down ? 1.3 : 1.0)
        border.width: control.flat ? 1 : 0
        border.color: Theme.border
        opacity: control.enabled ? 1.0 : 0.4
    }
}
