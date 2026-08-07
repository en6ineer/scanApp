import QtQuick
import QtQuick.Controls.Basic
import NewQTScanApp

// Точка входа. Здесь только окно и вызов оркестратора (view/AppShell.qml).
// Никакой логики и никаких экранов тут быть не должно — страницы живут
// в view/pages/, переходы между ними ведёт controller/Router.qml.
ApplicationWindow {
    id: window

    width: 420
    height: 800
    minimumWidth: 320
    minimumHeight: 480
    visible: true
    title: qsTr("QT Scan")

    AppShell {
        anchors.fill: parent
    }
}
