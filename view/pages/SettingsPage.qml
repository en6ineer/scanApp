import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import NewQTScanApp

// Настройки. Всё сохраняется сразу при изменении - кнопки "Сохранить" нет.
Page {
    id: page

    property string routeName: "settings"
    property string pageTitle: qsTr("Настройки")

    background: Rectangle { color: Theme.background }

    // Системный выбор папки. На Android - штатный диалог, он выдаёт
    // приложению право писать в выбранную папку.
    FolderDialog {
        id: folderDialog

        title: qsTr("Папка для файлов")
        onAccepted: FileExporter.setFolder(selectedFolder)
    }

    ScrollView {
        id: scroll

        anchors.fill: parent
        anchors.margins: Theme.spacingMd
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: scroll.availableWidth
            spacing: Theme.spacingMd

            // Список
            SettingsSection {
                Layout.fillWidth: true
                title: qsTr("Список")

                AppCheckBox {
                    width: parent.width
                    text: qsTr("Колонка «Количество»")
                    description: qsTr("Показывать количество в списке и выгружать его в CSV")
                    checked: AppSettings.qtyColumnEnabled
                    onToggled: AppSettings.qtyColumnEnabled = checked
                }

                AppCheckBox {
                    width: parent.width
                    text: qsTr("Спрашивать количество после скана")
                    description: qsTr("Сразу после кода открывать ввод количества")
                    enabled: AppSettings.qtyColumnEnabled
                    checked: AppSettings.askQtyOnScan
                    onToggled: AppSettings.askQtyOnScan = checked
                }
            }

            // Сохранение в файл
            SettingsSection {
                Layout.fillWidth: true
                title: qsTr("Файл")

                // Формат
                RowLayout {
                    width: parent.width
                    spacing: Theme.spacingSm

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Формат файла")
                        color: Theme.textPrimary
                        font.pixelSize: Theme.fontBody
                        wrapMode: Text.WordWrap
                    }

                    AppButton {
                        text: "CSV"
                        flat: AppSettings.exportFormat !== "csv"
                        implicitWidth: Theme.touchTarget + Theme.spacingMd
                        onClicked: AppSettings.exportFormat = "csv"
                    }

                    AppButton {
                        text: "JSON"
                        flat: AppSettings.exportFormat !== "json"
                        implicitWidth: Theme.touchTarget + Theme.spacingMd
                        onClicked: AppSettings.exportFormat = "json"
                    }
                }

                Text {
                    width: parent.width
                    text: qsTr("Формат, название и папка — для новых списков. Список, открытый из файла, сохраняется в тот же файл.")
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WordWrap
                }

                // Разделитель - только для CSV.
                RowLayout {
                    width: parent.width
                    spacing: Theme.spacingSm
                    enabled: AppSettings.exportFormat === "csv"
                    opacity: enabled ? 1.0 : 0.4

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Разделитель колонок CSV")
                        color: Theme.textPrimary
                        font.pixelSize: Theme.fontBody
                        wrapMode: Text.WordWrap
                    }

                    AppButton {
                        text: ";"
                        flat: AppSettings.csvSeparator !== ";"
                        implicitWidth: Theme.touchTarget
                        onClicked: AppSettings.csvSeparator = ";"
                    }

                    AppButton {
                        text: ","
                        flat: AppSettings.csvSeparator !== ","
                        implicitWidth: Theme.touchTarget
                        onClicked: AppSettings.csvSeparator = ","
                    }
                }

                // Имя файла
                AppTextField {
                    id: prefixField

                    width: parent.width
                    label: qsTr("Название файла")
                    placeholderText: AppSettings.defaultFileNamePrefix()
                    inputMethodHints: Qt.ImhNoPredictiveText
                    hint: qsTr("К названию добавляются дата и время. Пример:\n%1").arg(FileExporter.sampleFileName)
                    Component.onCompleted: text = AppSettings.fileNamePrefix
                    onEditingFinished: AppSettings.fileNamePrefix = text

                    // Запрещённые в имени файла символы настройка выбрасывает
                    // (а пустое имя заменяет на "Штрихкоды") - показываем итог.
                    Connections {
                        target: AppSettings
                        function onFileNamePrefixChanged() {
                            prefixField.text = AppSettings.fileNamePrefix
                        }
                    }
                }

                // Папка
                Column {
                    width: parent.width
                    spacing: Theme.spacingXs

                    Text {
                        width: parent.width
                        text: qsTr("Папка для файлов")
                        color: Theme.textSecondary
                        font.pixelSize: Theme.fontSmall
                    }

                    Text {
                        width: parent.width
                        text: FileExporter.folderLabel
                        color: Theme.textPrimary
                        font.pixelSize: Theme.fontBody
                        wrapMode: Text.WrapAnywhere
                    }
                }

                RowLayout {
                    width: parent.width
                    spacing: Theme.spacingSm

                    AppButton {
                        Layout.fillWidth: true
                        text: qsTr("Выбрать папку")
                        onClicked: folderDialog.open()
                    }

                    AppButton {
                        Layout.fillWidth: true
                        text: qsTr("Авто")
                        flat: true
                        visible: FileExporter.hasCustomFolder
                        onClicked: FileExporter.resetFolder()
                    }
                }

                Text {
                    width: parent.width
                    text: FileExporter.lastPath.length > 0
                          ? qsTr("Последний файл:\n%1").arg(FileExporter.lastPath)
                          : qsTr("Файл ещё не сохранялся. Кнопка — на главной странице.")
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WrapAnywhere
                }
            }

            // Отправка на сервер
            SettingsSection {
                Layout.fillWidth: true
                title: qsTr("Отправка на сервер (JSON)")

                AppTextField {
                    width: parent.width
                    label: qsTr("Адрес")
                    placeholderText: "https://server/hs/scan/barcodes"
                    inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                    // Биндинг не ставим: ввод оператора его всё равно оборвёт.
                    Component.onCompleted: text = AppSettings.httpUrl
                    onEditingFinished: AppSettings.httpUrl = text.trim()
                }

                AppTextField {
                    width: parent.width
                    label: qsTr("Логин")
                    inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                    Component.onCompleted: text = AppSettings.httpLogin
                    onEditingFinished: AppSettings.httpLogin = text
                }

                AppTextField {
                    width: parent.width
                    label: qsTr("Пароль")
                    echoMode: TextInput.Password
                    inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                    Component.onCompleted: text = AppSettings.httpPassword
                    onEditingFinished: AppSettings.httpPassword = text
                }

                AppCheckBox {
                    width: parent.width
                    text: qsTr("Игнорировать ошибки сертификата")
                    description: qsTr("Нужно для https с самоподписанным сертификатом")
                    checked: AppSettings.ignoreSslErrors
                    onToggled: AppSettings.ignoreSslErrors = checked
                }

                AppCheckBox {
                    width: parent.width
                    text: qsTr("Очищать список после отправки")
                    checked: AppSettings.clearAfterSend
                    onToggled: AppSettings.clearAfterSend = checked
                }

                AppButton {
                    width: parent.width
                    text: HttpSender.busy ? qsTr("Отправка…") : qsTr("Отправить сейчас")
                    enabled: HttpSender.canSend
                    onClicked: HttpSender.send()
                }

                Text {
                    width: parent.width
                    text: HttpSender.lastResponse.length > 0
                          ? qsTr("Ответ сервера:\n%1").arg(HttpSender.lastResponse)
                          : qsTr("Запросов ещё не было")
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WrapAnywhere
                    maximumLineCount: 8
                    elide: Text.ElideRight
                }
            }

            // Контакты автора
            // Не через qsTr(): ник и почта не переводятся.
            Column {
                Layout.fillWidth: true
                Layout.topMargin: Theme.spacingLg
                Layout.bottomMargin: Theme.spacingMd
                spacing: 2

                Text {
                    width: parent.width
                    text: "@en6ineer"
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontSmall
                    horizontalAlignment: Text.AlignHCenter
                }
            }
        }
    }
}
