import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import NewQTScanApp

// Строка списка. Длинные коды переносятся на вторую строку
ItemDelegate {
    id: control

    property string code: ""
    property int qty: 1
    property bool qtyVisible: true

    implicitHeight: Math.max(Theme.touchTarget, row.implicitHeight + Theme.spacingSm * 2)
    padding: Theme.spacingSm

    // Нажатие по строке - открыть редактирование позиции.
    signal editRequested()

    background: Rectangle {
        color: control.down ? Theme.surfaceAlt : Theme.surface
        border.width: 1
        border.color: Theme.border
        radius: Theme.radius
    }

    contentItem: RowLayout {
        id: row

        spacing: Theme.spacingSm

        Text {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            text: control.code
            color: Theme.textPrimary
            font.pixelSize: Theme.fontBody - 2
            font.family: "monospace"
            wrapMode: Text.WrapAnywhere
            maximumLineCount: 2
            elide: Text.ElideRight
        }

        Text {
            // Ширина под четыре цифры; больше - шрифт сжимается, а не режется.
            Layout.preferredWidth: 52
            Layout.fillHeight: true
            text: control.qty
            color: Theme.textPrimary
            font.pixelSize: Theme.fontTitle
            font.bold: true
            horizontalAlignment: Text.AlignRight
            verticalAlignment: Text.AlignVCenter
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: Theme.fontSmall - 2
            visible: control.qtyVisible
        }
    }

    onClicked: control.editRequested()
}
