import QtQuick
import QtQuick.Controls.Basic
import NewQTScanApp

// Поле ввода с подписью сверху
Column {
    id: control

    property alias label: caption.text
    property alias text: input.text
    property alias placeholderText: input.placeholderText
    property alias echoMode: input.echoMode
    property alias inputMethodHints: input.inputMethodHints
    property alias validator: input.validator
    property alias readOnly: input.readOnly
    // Подсказка под полем.
    property alias hint: hintLabel.text
    // Код удобнее читать моноширинным.
    property bool monospace: false

    signal editingFinished()

    // Поставить курсор в поле (сам Column фокус не принимает).
    function focusInput() {
        input.forceActiveFocus()
    }

    spacing: Theme.spacingXs

    Text {
        id: caption

        width: parent.width
        color: Theme.textSecondary
        font.pixelSize: Theme.fontSmall
        visible: text.length > 0
        elide: Text.ElideRight
    }

    TextField {
        id: input

        width: parent.width
        implicitHeight: Theme.touchTarget

        color: Theme.textPrimary
        font.pixelSize: Theme.fontBody
        font.family: control.monospace ? "monospace" : Qt.application.font.family
        placeholderTextColor: Theme.textSecondary
        selectByMouse: true

        background: Rectangle {
            color: input.readOnly ? Theme.surfaceAlt : Theme.surface
            radius: Theme.radius
            border.width: input.activeFocus ? 2 : 1
            border.color: input.activeFocus ? Theme.accent : Theme.border
        }

        onEditingFinished: control.editingFinished()
    }

    Text {
        id: hintLabel

        width: parent.width
        color: Theme.textSecondary
        font.pixelSize: Theme.fontSmall
        visible: text.length > 0
        wrapMode: Text.WordWrap
    }
}
