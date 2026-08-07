pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import NewQTScanApp

// Список набранного товара.
Page {
    id: page

    property string routeName: "history"
    property string pageTitle: qsTr("Список")

    background: Rectangle { color: Theme.background }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingMd
        spacing: Theme.spacingSm

        ListView {
            id: list

            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: Theme.spacingSm
            model: ScanStore.items

            delegate: ScanRow {
                required property int index
                required property var model

                width: list.width

                code: model.code
                symbology: model.symbology
                qty: model.qty
                timestamp: model.timestamp

                onIncremented: ScanStore.setQty(index, model.qty + 1)
                onDecremented: ScanStore.setQty(index, model.qty - 1)
            }

            Text {
                anchors.centerIn: parent
                visible: list.count === 0
                text: qsTr("Пока ничего не отсканировано")
                color: Theme.textSecondary
                font.pixelSize: Theme.fontBody
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingSm

            AppButton {
                Layout.fillWidth: true
                text: qsTr("Сканировать ещё")
                onClicked: Router.replace("scan")
            }

            AppButton {
                Layout.fillWidth: true
                text: qsTr("Очистить")
                flat: true
                accentColor: Theme.danger
                enabled: ScanStore.count > 0
                onClicked: confirmClear.open()
            }
        }
    }

    Dialog {
        id: confirmClear
        anchors.centerIn: parent
        modal: true
        title: qsTr("Очистить список?")
        standardButtons: Dialog.Yes | Dialog.No
        onAccepted: ScanController.clearAll()
    }
}
