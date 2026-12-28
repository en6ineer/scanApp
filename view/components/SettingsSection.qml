import QtQuick
import QtQuick.Controls.Basic
import NewQTScanApp

// Сворачиваемый раздел настроек
Column {
    id: control

    property string title: ""
    // По умолчанию свёрнут: оператор открывает только то, что ему нужно.
    property bool expanded: false

    default property alias content: body.data

    spacing: Theme.spacingXs

    // Заголовок - целиком кнопка, высотой под палец в перчатке.
    ItemDelegate {
        id: header

        width: parent.width
        implicitHeight: Theme.touchTarget
        leftPadding: Theme.spacingSm
        rightPadding: Theme.spacingSm

        background: Rectangle {
            color: header.down ? Theme.surfaceAlt : Theme.surface
            radius: Theme.radius
            border.width: 1
            border.color: control.expanded ? Theme.accent : Theme.border
        }

        contentItem: Item {
            Text {
                anchors.left: parent.left
                anchors.right: arrow.left
                anchors.rightMargin: Theme.spacingSm
                anchors.verticalCenter: parent.verticalCenter
                text: control.title
                color: control.expanded ? Theme.accent : Theme.textPrimary
                font.pixelSize: Theme.fontBody
                font.bold: true
                elide: Text.ElideRight
            }

            Text {
                id: arrow

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                // "›" - есть в любом шрифте Android (как "‹" на кнопке "назад"),
                // а "▾" на ТСД рисовался квадратиком с крестиком.
                text: "›"
                rotation: control.expanded ? 90 : 0
                color: Theme.textSecondary
                font.pixelSize: Theme.fontTitle

                Behavior on rotation { NumberAnimation { duration: 120 } }
            }
        }

        onClicked: control.expanded = !control.expanded
    }

    Rectangle {
        width: parent.width
        height: body.implicitHeight + Theme.spacingMd
        visible: control.expanded
        color: Theme.surface
        radius: Theme.radius
        border.width: 1
        border.color: Theme.border

        Column {
            id: body

            x: Theme.spacingSm
            y: Theme.spacingSm
            width: parent.width - Theme.spacingSm * 2
            spacing: Theme.spacingSm
        }
    }
}
