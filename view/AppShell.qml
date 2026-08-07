pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import NewQTScanApp

// Каркас приложения: шапка + StackView + нижняя навигация.
// Всю навигацию ведёт синглтон Router (controller/Router.qml).
// Main.qml просто вставляет этот компонент в окно.
Item {
    id: shell

    // Текущая страница. Тип var — обращаемся к её routeName/pageTitle динамически.
    readonly property var currentPage: stack.currentItem

    // Какие маршруты показывать в нижней панели.
    property var tabs: [
        { route: "home",    label: qsTr("Главная") },
        { route: "scan",    label: qsTr("Скан") },
        { route: "history", label: qsTr("Список") }
    ]

    Component.onCompleted: Router.stack = stack

    Rectangle {
        anchors.fill: parent
        color: Theme.background
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ── Шапка ───────────────────────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.touchTarget
            color: Theme.surface

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.spacingSm
                anchors.rightMargin: Theme.spacingSm
                spacing: Theme.spacingSm

                AppButton {
                    text: "‹"
                    flat: true
                    implicitWidth: 44
                    visible: Router.canGoBack
                    font.pixelSize: Theme.fontTitle
                    onClicked: Router.back()
                }

                Text {
                    Layout.fillWidth: true
                    text: shell.currentPage && shell.currentPage.pageTitle
                          ? shell.currentPage.pageTitle : qsTr("QT Scan")
                    color: Theme.textPrimary
                    font.pixelSize: Theme.fontTitle
                    font.bold: true
                    elide: Text.ElideRight
                    verticalAlignment: Text.AlignVCenter
                }

                Text {
                    text: ScanStore.count > 0 ? ScanStore.count + " поз. / " + ScanStore.totalQty + " шт." : ""
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontSmall
                }
            }

            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 1
                color: Theme.border
            }
        }

        // ── Страницы ────────────────────────────────────────────────────────
        StackView {
            id: stack
            Layout.fillWidth: true
            Layout.fillHeight: true
            initialItem: Router.urlFor(Router.startRoute)

            // Аппаратная кнопка "Назад" на Android.
            focus: true
            Keys.onBackPressed: (event) => {
                if (Router.canGoBack) {
                    Router.back()
                    event.accepted = true
                }
            }
        }

        // ── Нижняя навигация ────────────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.touchTarget
            color: Theme.surface

            Rectangle {
                width: parent.width
                height: 1
                color: Theme.border
            }

            RowLayout {
                anchors.fill: parent
                anchors.topMargin: 1
                spacing: 0

                Repeater {
                    model: shell.tabs

                    delegate: ItemDelegate {
                        id: tab

                        required property var modelData

                        readonly property bool active: Router.currentRoute === modelData.route

                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        background: Rectangle {
                            color: tab.down ? Theme.surfaceAlt : "transparent"
                        }

                        contentItem: Text {
                            text: tab.modelData.label
                            color: tab.active ? Theme.accent : Theme.textSecondary
                            font.pixelSize: Theme.fontSmall
                            font.bold: tab.active
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }

                        onClicked: Router.replace(tab.modelData.route)
                    }
                }
            }
        }
    }
}
