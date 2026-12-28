import QtQuick
import QtQuick.Controls.Basic
import NewQTScanApp

// Кнопка. Текст уменьшается, если не влезает
Button {
    id: control

    // flat уже есть у Button: true => контурная кнопка, false => заливка accentColor.
    property color accentColor: Theme.accent
    // До какого размера можно сжимать текст.
    property int minFontSize: Theme.fontSmall - 4

    implicitHeight: Theme.touchTarget
    leftPadding: Theme.spacingSm
    rightPadding: Theme.spacingSm
    font.pixelSize: Theme.fontBody
    font.bold: true

    contentItem: Text {
        text: control.text
        font: control.font
        color: control.flat ? control.accentColor : "#ffffff"
        opacity: control.enabled ? 1.0 : 0.4
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        // Сжимаем шрифт под размер кнопки, а не обрезаем надпись.
        fontSizeMode: Text.Fit
        minimumPixelSize: control.minFontSize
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
