import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import NewQTScanApp

// Вопрос Да/Нет. Кнопки свои, стандартные Qt подписывает по-английски
Dialog {
    id: control

    property string text: ""
    property string acceptText: qsTr("Да")
    property string rejectText: qsTr("Нет")
    // Красная кнопка "Да" - для необратимых действий (очистка, замена).
    property bool destructive: false

    anchors.centerIn: parent
    width: Math.min(parent ? parent.width - Theme.spacingMd * 2 : 360, 420)
    modal: true
    padding: Theme.spacingMd

    contentItem: Text {
        text: control.text
        visible: text.length > 0
        color: Theme.textPrimary
        font.pixelSize: Theme.fontBody
        wrapMode: Text.WordWrap
    }

    footer: RowLayout {
        spacing: Theme.spacingSm

        // Поля по краям задаём кнопкам: футер Dialog растягивается во всю ширину.
        AppButton {
            Layout.fillWidth: true
            Layout.leftMargin: Theme.spacingMd
            Layout.bottomMargin: Theme.spacingMd
            text: control.rejectText
            flat: true
            onClicked: control.reject()
        }

        AppButton {
            Layout.fillWidth: true
            Layout.rightMargin: Theme.spacingMd
            Layout.bottomMargin: Theme.spacingMd
            text: control.acceptText
            accentColor: control.destructive ? Theme.danger : Theme.accent
            onClicked: control.accept()
        }
    }
}
