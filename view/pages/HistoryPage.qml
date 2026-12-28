pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import NewQTScanApp

// Список кодов, по нажатию на строку открывается правка
Page {
    id: page

    property string routeName: "history"
    property string pageTitle: qsTr("Список")

    background: Rectangle { color: Theme.background }

    ColumnLayout {
        anchors.fill: parent
        // маленькие отступы, экран узкий
        anchors.margins: Theme.spacingXs
        spacing: 0

        ListView {
            id: list

            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: Theme.spacingXs
            model: ScanStore.items

            delegate: ScanRow {
                required property int index
                required property var model

                width: list.width

                code: model.code
                qty: model.qty
                qtyVisible: AppSettings.qtyColumnEnabled

                onEditRequested: ScanController.edit(model.code)
            }

            Text {
                anchors.centerIn: parent
                visible: list.count === 0
                width: list.width - Theme.spacingMd * 2
                text: qsTr("Пока ничего не отсканировано.\nНажмите кнопку сканирования на ТСД.")
                color: Theme.textSecondary
                font.pixelSize: Theme.fontBody
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }
        }
    }
}
