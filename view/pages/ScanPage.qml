pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import NewQTScanApp

// Экран сканирования.
//
// Аппаратный сканер ТСД в режиме keyboard-wedge просто "печатает" код в поле
// с фокусом и жмёт Enter — поэтому поле ввода всегда держит фокус.
// Когда подключим камеру/нативный Android-intent — вызывать нужно тот же
// ScanController.submit(code), остальной экран менять не придётся.
Page {
    id: page

    property string routeName: "scan"
    property string pageTitle: qsTr("Сканирование")

    background: Rectangle { color: Theme.background }

    // Текст статуса под полем ввода.
    property string statusText: qsTr("Ожидание кода…")
    property color statusColor: Theme.textSecondary

    Connections {
        target: ScanController
        function onAccepted(code, symbology) {
            page.statusText = qsTr("Принято: %1 (%2)").arg(code).arg(symbology)
            page.statusColor = Theme.success
        }
        function onRejected(code, reason) {
            page.statusText = qsTr("Отклонено: %1").arg(reason)
            page.statusColor = Theme.danger
        }
    }

    function commit() {
        if (ScanController.submit(input.text, ""))
            input.clear()
        else
            input.selectAll()
        input.forceActiveFocus()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingMd
        spacing: Theme.spacingMd

        Text {
            Layout.fillWidth: true
            text: qsTr("Наведите сканер и нажмите курок,\nлибо введите код вручную")
            color: Theme.textSecondary
            font.pixelSize: Theme.fontSmall
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        TextField {
            id: input

            Layout.fillWidth: true
            Layout.preferredHeight: Theme.touchTarget

            placeholderText: qsTr("Штрих-код / QR")
            font.pixelSize: Theme.fontTitle
            font.family: "monospace"
            color: Theme.textPrimary
            inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
            horizontalAlignment: Text.AlignHCenter

            background: Rectangle {
                color: Theme.surface
                radius: Theme.radius
                border.width: input.activeFocus ? 2 : 1
                border.color: input.activeFocus ? Theme.accent : Theme.border
            }

            // Сканер завершает передачу нажатием Enter.
            onAccepted: page.commit()

            // Держим фокус: без него keyboard-wedge не сработает.
            Component.onCompleted: forceActiveFocus()
            onActiveFocusChanged: if (!activeFocus) refocus.restart()

            Timer {
                id: refocus
                interval: 100
                onTriggered: input.forceActiveFocus()
            }
        }

        Text {
            Layout.fillWidth: true
            text: page.statusText
            color: page.statusColor
            font.pixelSize: Theme.fontBody
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        AppButton {
            Layout.fillWidth: true
            text: qsTr("Добавить")
            enabled: input.text.trim().length > 0
            onClicked: page.commit()
        }

        // Последние принятые коды — чтобы оператор видел, что запись прошла.
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.surface
            radius: Theme.radius
            border.width: 1
            border.color: Theme.border

            ListView {
                anchors.fill: parent
                anchors.margins: Theme.spacingSm
                clip: true
                spacing: Theme.spacingXs
                model: ScanStore.items

                delegate: Row {
                    id: row

                    required property string code
                    required property int qty

                    spacing: Theme.spacingSm

                    Text {
                        text: row.code
                        color: Theme.textPrimary
                        font.pixelSize: Theme.fontSmall
                        font.family: "monospace"
                    }
                    Text {
                        text: "× " + row.qty
                        color: Theme.textSecondary
                        font.pixelSize: Theme.fontSmall
                    }
                }
            }
        }

        AppButton {
            Layout.fillWidth: true
            text: qsTr("К списку (%1)").arg(ScanStore.count)
            flat: true
            onClicked: Router.replace("history")
        }
    }
}
