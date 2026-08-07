import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import NewQTScanApp

// Шаблон страницы. Копируй этот файл, когда добавляешь новую.
// Обязательные свойства: routeName (совпадает с ключом в Router.routes) и pageTitle.
Page {
    id: page

    property string routeName: "home"
    property string pageTitle: qsTr("Главная")

    background: Rectangle { color: Theme.background }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacingMd
        spacing: Theme.spacingMd

        Item { Layout.fillHeight: true }

        Text {
            Layout.fillWidth: true
            text: qsTr("Учёт товара")
            color: Theme.textPrimary
            font.pixelSize: Theme.fontDisplay
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
        }

        Text {
            Layout.fillWidth: true
            text: ScanStore.count === 0
                  ? qsTr("Список пуст")
                  : qsTr("Позиций: %1 · единиц: %2").arg(ScanStore.count).arg(ScanStore.totalQty)
            color: Theme.textSecondary
            font.pixelSize: Theme.fontBody
            horizontalAlignment: Text.AlignHCenter
        }

        Item { Layout.fillHeight: true }

        AppButton {
            Layout.fillWidth: true
            text: qsTr("Сканировать")
            onClicked: Router.replace("scan")
        }

        AppButton {
            Layout.fillWidth: true
            text: qsTr("Открыть список")
            flat: true
            onClicked: Router.replace("history")
        }
    }
}
