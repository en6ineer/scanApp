import QtQuick
import QtQuick.Controls.Basic
import NewQTScanApp

// Главное окно, всё остальное в AppShell
ApplicationWindow {
    id: window

    width: 420
    height: 800
    minimumWidth: 320
    minimumHeight: 480
    visible: true
    title: "1Sklad"

    AppShell {
        anchors.fill: parent
    }
}
