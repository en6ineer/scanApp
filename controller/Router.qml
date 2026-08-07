pragma Singleton

import QtQuick

// CONTROLLER. Оркестратор окон/страниц.
//
// ── КАК ДОБАВИТЬ НОВУЮ СТРАНИЦУ ──────────────────────────────────────────────
// 1. Создать файл view/pages/MyPage.qml (за основу взять любую существующую).
// 2. Дописать его путь в QML_FILES в CMakeLists.txt.
// 3. Добавить одну строку в routes ниже:  "my": "../view/pages/MyPage.qml"
// 4. Переход:  Router.push("my")   или  Router.push("my", { productId: 42 })
// Больше нигде ничего менять не нужно.
// ─────────────────────────────────────────────────────────────────────────────
QtObject {
    id: root

    // Реестр маршрутов: имя -> путь к QML-файлу (относительно этого файла).
    readonly property var routes: ({
        "home":    "../view/pages/HomePage.qml",
        "scan":    "../view/pages/ScanPage.qml",
        "history": "../view/pages/HistoryPage.qml"
    })

    // С какого маршрута стартует приложение.
    readonly property string startRoute: "home"

    // Сюда AppShell подкладывает свой StackView. Напрямую трогать не нужно.
    property var stack: null

    readonly property string currentRoute: (stack && stack.currentItem && stack.currentItem.routeName)
                                           ? stack.currentItem.routeName : ""
    readonly property bool canGoBack: stack ? stack.depth > 1 : false

    signal navigationFailed(string route, string reason)

    function urlFor(name) {
        const path = routes[name]
        if (path === undefined)
            return ""
        return Qt.resolvedUrl(path)
    }

    // Открыть страницу поверх текущей (с возможностью вернуться назад).
    function push(name, props) {
        const url = urlFor(name)
        if (url === "") {
            console.warn("Router: неизвестный маршрут '" + name + "'")
            root.navigationFailed(name, "unknown route")
            return null
        }
        if (!stack) {
            root.navigationFailed(name, "stack is not ready")
            return null
        }
        return stack.push(url, props ? props : {})
    }

    // Заменить текущую страницу (без накопления истории) — для нижней навигации.
    function replace(name, props) {
        const url = urlFor(name)
        if (url === "" || !stack) {
            root.navigationFailed(name, url === "" ? "unknown route" : "stack is not ready")
            return null
        }
        if (currentRoute === name)
            return stack.currentItem
        return stack.replace(null, url, props ? props : {})
    }

    function back() {
        if (canGoBack)
            stack.pop()
    }

    function home() {
        if (stack)
            stack.pop(null)
    }
}
