pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import NewQTScanApp

// Открыть сохранённый список
Page {
    id: page

    property string routeName: "files"
    property string pageTitle: qsTr("Сохранённые списки")

    // Файл, ждущий подтверждения в диалоге.
    property string pendingUri: ""
    property string pendingName: ""

    background: Rectangle { color: Theme.background }

    function open(uri, name) {
        if (FileImporter.load(uri, name))
            Router.replace("history")
    }

    function choose(uri, name) {
        if (ScanStore.count === 0) {
            page.open(uri, name)
            return
        }
        page.pendingUri = uri
        page.pendingName = name
        confirmReplace.open()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingXs
        spacing: Theme.spacingXs

        Text {
            Layout.fillWidth: true
            Layout.leftMargin: Theme.spacingXs
            Layout.rightMargin: Theme.spacingXs
            text: qsTr("Папка: %1").arg(FileExporter.folderLabel)
            color: Theme.textSecondary
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WrapAnywhere
            maximumLineCount: 2
            elide: Text.ElideRight
        }

        ListView {
            id: list

            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: Theme.spacingXs
            model: FileImporter.files

            delegate: ItemDelegate {
                id: fileRow

                required property var modelData

                // К этому файлу привязан текущий список.
                readonly property bool current: ScanStore.fileUri.length > 0
                                                && ScanStore.fileUri === modelData.uri

                width: list.width
                implicitHeight: Math.max(Theme.touchTarget, info.implicitHeight + Theme.spacingSm * 2)
                padding: Theme.spacingSm

                background: Rectangle {
                    color: fileRow.down ? Theme.surfaceAlt : Theme.surface
                    border.width: fileRow.current ? 2 : 1
                    border.color: fileRow.current ? Theme.accent : Theme.border
                    radius: Theme.radius
                }

                contentItem: Column {
                    id: info

                    spacing: 2

                    Text {
                        width: parent.width
                        text: fileRow.modelData.name
                        color: Theme.textPrimary
                        font.pixelSize: Theme.fontBody - 2
                        wrapMode: Text.WrapAnywhere
                        maximumLineCount: 2
                        elide: Text.ElideRight
                    }

                    Text {
                        width: parent.width
                        text: {
                            const when = Qt.formatDateTime(fileRow.modelData.modified, "dd.MM.yyyy hh:mm")
                            if (!fileRow.current)
                                return when
                            return ScanStore.saved ? qsTr("%1 · открыт сейчас").arg(when)
                                                   : qsTr("%1 · открыт, есть изменения").arg(when)
                        }
                        color: fileRow.current ? Theme.accent : Theme.textSecondary
                        font.pixelSize: Theme.fontSmall
                        elide: Text.ElideRight
                    }
                }

                onClicked: page.choose(modelData.uri, modelData.name)
            }

            Text {
                anchors.centerIn: parent
                visible: list.count === 0
                width: list.width - Theme.spacingMd * 2
                text: qsTr("Сохранённых списков нет.\nСохраните список кнопкой на главной или выберите другую папку в настройках.")
                color: Theme.textSecondary
                font.pixelSize: Theme.fontBody
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }
        }

        AppButton {
            Layout.fillWidth: true
            text: qsTr("Обновить")
            flat: true
            onClicked: FileImporter.refresh()
        }
    }

    ConfirmDialog {
        id: confirmReplace

        title: qsTr("Заменить текущий список?")
        text: {
            let message = qsTr("В текущем списке позиций: %1. Он будет очищен и заменён содержимым файла «%2».")
                          .arg(ScanStore.count).arg(page.pendingName)
            if (!ScanStore.saved)
                message += "\n\n" + qsTr("Внимание: текущий список не сохранён в файл!")
            return message
        }
        destructive: true
        onAccepted: page.open(page.pendingUri, page.pendingName)
    }

    Component.onCompleted: FileImporter.refresh()
}
