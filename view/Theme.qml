pragma Singleton

import QtQuick

// Единая палитра и размеры. Правим тут — меняется во всём приложении.
// Размеры подобраны под ТСД: крупные тач-зоны, работа в перчатках, яркий свет.
QtObject {
    id: root

    property bool darkMode: Application.styleHints.colorScheme === Qt.Dark

    readonly property color background:   darkMode ? "#141618" : "#f2f4f6"
    readonly property color surface:      darkMode ? "#1f2327" : "#ffffff"
    readonly property color surfaceAlt:   darkMode ? "#2a2f34" : "#e6eaee"
    readonly property color textPrimary:  darkMode ? "#f1f3f5" : "#15181b"
    readonly property color textSecondary:darkMode ? "#9aa4ae" : "#5c6670"
    readonly property color border:       darkMode ? "#343a40" : "#d3d9df"

    readonly property color accent:  "#2f80ed"
    readonly property color success: "#27ae60"
    readonly property color warning: "#f2994a"
    readonly property color danger:  "#eb5757"

    // Отступы
    readonly property int spacingXs: 4
    readonly property int spacingSm: 8
    readonly property int spacingMd: 16
    readonly property int spacingLg: 24

    readonly property int radius: 10

    // Минимальная высота кликабельного элемента для ТСД
    readonly property int touchTarget: 56

    // Типографика
    readonly property int fontSmall:  14
    readonly property int fontBody:   17
    readonly property int fontTitle:  22
    readonly property int fontDisplay: 32
}
