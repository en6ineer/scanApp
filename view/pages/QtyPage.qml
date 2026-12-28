pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import NewQTScanApp

// Правка позиции: штрихкод и количество.
// Возвращает { code, qty } через Router.back()
Page {
    id: page

    property string routeName: "qty"
    property string pageTitle: page.isNew ? qsTr("Новый код") : qsTr("Позиция")

    // Приходят от Router.push.
    property string code: ""
    property int qty: 1
    property bool isNew: false

    background: Rectangle { color: Theme.background }

    // Код от сканера, пока открыта эта страница.
    function acceptScan(value) {
        codeField.text = String(value).trim()
    }

    function apply() {
        const value = parseInt(qtyInput.text, 10)
        Router.back({
            code: codeField.text.trim(),
            qty: isNaN(value) || value < 0 ? page.qty : value
        })
    }

    // Прокрутка: на маленьком экране ТСД (и с открытой клавиатурой) кнопки
    // иначе уезжают под нижнюю навигацию.
    ScrollView {
        id: scroll

        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            x: Theme.spacingMd
            width: scroll.availableWidth - Theme.spacingMd * 2
            spacing: Theme.spacingMd

            Item { Layout.preferredHeight: Theme.spacingXs }

            AppTextField {
                id: codeField

                Layout.fillWidth: true
                label: qsTr("Штрихкод")
                placeholderText: qsTr("введите или отсканируйте")
                monospace: true
                inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                hint: page.isNew ? "" : qsTr("Пустой штрихкод — позиция будет удалена.")
                text: page.code
            }

            // Количество
            ColumnLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingSm
                visible: AppSettings.qtyColumnEnabled

                Text {
                    Layout.fillWidth: true
                    text: qsTr("Количество")
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontSmall
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.spacingSm

                    AppButton {
                        Layout.preferredWidth: Theme.touchTarget + Theme.spacingMd
                        Layout.preferredHeight: Theme.touchTarget + Theme.spacingMd
                        text: "−"
                        font.pixelSize: Theme.fontDisplay
                        onClicked: qtyInput.text = Math.max(0, (parseInt(qtyInput.text, 10) || 0) - 1)
                    }

                    TextField {
                        id: qtyInput

                        Layout.fillWidth: true
                        Layout.preferredHeight: Theme.touchTarget + Theme.spacingMd

                        text: page.qty
                        color: Theme.textPrimary
                        font.pixelSize: Theme.fontDisplay
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        inputMethodHints: Qt.ImhDigitsOnly
                        validator: IntValidator { bottom: 0; top: 999999 }
                        selectByMouse: true

                        background: Rectangle {
                            color: Theme.surface
                            radius: Theme.radius
                            border.width: qtyInput.activeFocus ? 2 : 1
                            border.color: qtyInput.activeFocus ? Theme.accent : Theme.border
                        }

                        // Enter с клавиатуры ТСД = подтвердить.
                        onAccepted: page.apply()
                    }

                    AppButton {
                        Layout.preferredWidth: Theme.touchTarget + Theme.spacingMd
                        Layout.preferredHeight: Theme.touchTarget + Theme.spacingMd
                        text: "+"
                        font.pixelSize: Theme.fontDisplay
                        onClicked: qtyInput.text = (parseInt(qtyInput.text, 10) || 0) + 1
                    }
                }

                // Частые значения - быстрее, чем набирать руками в перчатках.
                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.spacingSm

                    Repeater {
                        model: [1, 5, 10, 20]

                        delegate: AppButton {
                            required property int modelData

                            Layout.fillWidth: true
                            text: modelData
                            flat: true
                            onClicked: qtyInput.text = modelData
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    visible: !page.isNew
                    text: qsTr("Количество 0 — позиция будет удалена.")
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WordWrap
                }
            }

            AppButton {
                Layout.fillWidth: true
                text: qsTr("Готово")
                enabled: !page.isNew || codeField.text.trim().length > 0
                onClicked: page.apply()
            }

            AppButton {
                Layout.fillWidth: true
                text: qsTr("Отмена")
                flat: true
                onClicked: Router.back()
            }

            Item { Layout.preferredHeight: Theme.spacingSm }
        }
    }

    // Новый код - сразу в поле штрихкода, правка - в количество
    // (чаще всего правят именно его).
    Component.onCompleted: {
        if (page.isNew || !AppSettings.qtyColumnEnabled) {
            codeField.focusInput()
        } else {
            qtyInput.forceActiveFocus()
            qtyInput.selectAll()
        }
    }
}
