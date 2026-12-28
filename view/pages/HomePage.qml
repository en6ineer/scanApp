import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import NewQTScanApp

// Главная: сводка и действия со списком
Page {
    id: page

    property string routeName: "home"
    property string pageTitle: qsTr("Главная")

    background: Rectangle { color: Theme.background }

    // Прокрутка - кнопок много, а экран у ТСД маленький.
    ScrollView {
        id: scroll

        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            x: Theme.spacingMd
            width: scroll.availableWidth - Theme.spacingMd * 2
            spacing: Theme.spacingSm

            Item { Layout.preferredHeight: Theme.spacingSm }

            // Сводка
            Text {
                Layout.fillWidth: true
                text: ScanStore.count === 0
                      ? qsTr("Список пуст")
                      : (AppSettings.qtyColumnEnabled
                         ? qsTr("Позиций: %1 · единиц: %2").arg(ScanStore.count).arg(ScanStore.totalQty)
                         : qsTr("Позиций: %1").arg(ScanStore.count))
                color: Theme.textPrimary
                font.pixelSize: Theme.fontTitle
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }

            // Состояние файла: сохранён / есть изменения / ещё не сохранялся.
            Text {
                Layout.fillWidth: true
                visible: ScanStore.count > 0 || ScanStore.fileName.length > 0
                text: {
                    if (ScanStore.saved)
                        return qsTr("✓ Сохранён: %1").arg(ScanStore.fileName)
                    if (ScanStore.fileName.length > 0)
                        return qsTr("Есть несохранённые изменения\nФайл: %1").arg(ScanStore.fileName)
                    return qsTr("Новый список, ещё не сохранён")
                }
                color: ScanStore.saved ? Theme.success : Theme.warning
                font.pixelSize: Theme.fontSmall
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WrapAnywhere
            }

            Text {
                Layout.fillWidth: true
                visible: ScanBroadcast.listening
                text: qsTr("Нажмите кнопку сканирования на ТСД — код сразу попадёт в список")
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSmall
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }

            // Если приём от сканера не поднялся - об этом надо сказать сразу.
            Text {
                Layout.fillWidth: true
                visible: ScanBroadcast.available && !ScanBroadcast.listening
                text: qsTr("Приём от сканера не включён. В утилите сканера ТСД выберите режим «Output to broadcast».")
                color: Theme.warning
                font.pixelSize: Theme.fontSmall
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }

            Item { Layout.preferredHeight: Theme.spacingSm }

            // Действия со списком
            AppButton {
                Layout.fillWidth: true
                text: qsTr("Сохранить")
                // Уже сохранён и не менялся - сохранять нечего. Если список
                // открыт из файла, сохранение перезапишет тот же файл.
                enabled: ScanStore.count > 0 && !ScanStore.saved
                onClicked: FileExporter.exportNow()
            }

            AppButton {
                Layout.fillWidth: true
                text: HttpSender.busy ? qsTr("Отправка…") : qsTr("Отправить на сервер")
                enabled: HttpSender.canSend
                onClicked: HttpSender.send()
            }

            AppButton {
                Layout.fillWidth: true
                text: qsTr("Открыть сохранённый список")
                flat: true
                onClicked: Router.push("files")
            }

            AppButton {
                Layout.fillWidth: true
                text: qsTr("Ввести код вручную")
                flat: true
                onClicked: ScanController.addManual()
            }

            AppButton {
                Layout.fillWidth: true
                text: qsTr("Очистить список")
                flat: true
                accentColor: Theme.danger
                enabled: ScanStore.count > 0
                onClicked: confirmClear.open()
            }

            Item { Layout.preferredHeight: Theme.spacingSm }
        }
    }

    ConfirmDialog {
        id: confirmClear

        title: qsTr("Очистить список?")
        text: ScanStore.saved
              ? qsTr("Начнётся новый список. Сохранённый файл останется в папке.")
              : qsTr("Внимание: в списке есть несохранённые изменения, они пропадут.")
        destructive: true
        onAccepted: ScanController.clearAll()
    }
}
