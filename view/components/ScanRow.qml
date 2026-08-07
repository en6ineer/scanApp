import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import NewQTScanApp

// Строка списка отсканированных кодов.
ItemDelegate {
    id: control

    property string code: ""
    property string symbology: ""
    property int qty: 1
    property double timestamp: 0

    signal incremented()
    signal decremented()

    implicitHeight: Theme.touchTarget + Theme.spacingSm
    padding: Theme.spacingSm

    background: Rectangle {
        color: control.down ? Theme.surfaceAlt : Theme.surface
        border.width: 1
        border.color: Theme.border
        radius: Theme.radius
    }

    contentItem: RowLayout {
        spacing: Theme.spacingSm

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                Layout.fillWidth: true
                text: control.code
                color: Theme.textPrimary
                font.pixelSize: Theme.fontBody
                font.family: "monospace"
                elide: Text.ElideMiddle
            }
            Text {
                Layout.fillWidth: true
                text: control.symbology + " · " + Qt.formatDateTime(new Date(control.timestamp), "dd.MM HH:mm:ss")
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideRight
            }
        }

        AppButton {
            text: "−"
            flat: true
            implicitWidth: 44
            onClicked: control.decremented()
        }

        Text {
            text: control.qty
            color: Theme.textPrimary
            font.pixelSize: Theme.fontTitle
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
            Layout.minimumWidth: 40
        }

        AppButton {
            text: "+"
            flat: true
            implicitWidth: 44
            onClicked: control.incremented()
        }
    }
}
