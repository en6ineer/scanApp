pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import NewQTScanApp

// Каркас приложения: шапка, страницы, нижнее меню
Item {
    id: shell

    // Текущая страница. Тип var - обращаемся к её routeName/pageTitle динамически.
    readonly property var currentPage: stack.currentItem

    // Какие маршруты показывать в нижней панели.
    property var tabs: [
        { route: "home",     label: qsTr("Главная") },
        { route: "history",  label: qsTr("Список") },
        { route: "settings", label: qsTr("Настройки") }
    ]

    // Код от сканера. Если открыта страница позиции, он идёт в её поле
    // штрихкода, иначе сразу в список
    Connections {
        target: ScanBroadcast
        function onBarcodeReceived(code) {
            const page = shell.currentPage
            if (Router.currentRoute === "qty" && page && typeof page.acceptScan === "function")
                page.acceptScan(code)
            else
                ScanController.submit(code)
        }
    }

    // Сквозные сообщения
    Connections {
        target: ScanController

        function onAccepted(code) {
            toast.show(qsTr("Добавлено: %1").arg(code), true)
        }
        function onRejected(code, reason) {
            toast.show(qsTr("Не добавлено: %1").arg(reason), false)
        }
    }

    Connections {
        target: FileExporter
        function onFinished(ok, message, path) {
            toast.show(message, ok)
        }
    }

    Connections {
        target: FileImporter
        function onFinished(ok, message) {
            toast.show(message, ok)
        }
    }

    Connections {
        target: HttpSender
        function onFinished(ok, message) {
            toast.show(message, ok)
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.background
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Шапка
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
                          ? shell.currentPage.pageTitle : "1Sklad"
                    color: Theme.textPrimary
                    font.pixelSize: Theme.fontTitle
                    font.bold: true
                    elide: Text.ElideRight
                    verticalAlignment: Text.AlignVCenter
                }

                Text {
                    text: {
                        if (ScanStore.count === 0)
                            return ""
                        return AppSettings.qtyColumnEnabled
                                ? qsTr("%1 поз. / %2 шт.").arg(ScanStore.count).arg(ScanStore.totalQty)
                                : qsTr("%1 поз.").arg(ScanStore.count)
                    }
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

        // Страницы
        NavigationHost {
            id: stack
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true   // страница не должна "выезжать" на шапку во время анимации

            // Аппаратная кнопка "Назад" на Android.
            // Если возвращаться некуда - событие не принимаем, и Android сам
            // свернёт приложение (привычное для оператора поведение).
            focus: true
            Keys.onBackPressed: (event) => {
                event.accepted = Router.back()
            }
        }

        // Нижняя навигация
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
                            // Вкладок четыре - на узком экране подписи сжимаем.
                            fontSizeMode: Text.Fit
                            minimumPixelSize: Theme.fontSmall - 4
                            elide: Text.ElideRight
                        }

                        onClicked: Router.replace(tab.modelData.route)
                    }
                }
            }
        }
    }

    // Всплывающие сообщения - поверх всего, но выше нижней панели.
    Toast {
        id: toast

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: Theme.spacingMd
        anchors.bottomMargin: Theme.touchTarget + Theme.spacingMd
    }
}
