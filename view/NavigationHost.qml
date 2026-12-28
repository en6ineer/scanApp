import QtQuick
import QtQuick.Controls.Basic
import NewQTScanApp

// Стек страниц и анимации переходов, команды приходят из Router
StackView {
    id: host

    // Вид анимации текущего перехода.
    property int kind: Router.Slide

    // Длительность: 0 - мгновенно (Instant или анимации выключены глобально).
    readonly property int dur: (kind === Router.Instant || !Router.animationsEnabled)
                               ? 0 : Router.durationMs

    // Насколько уезжает вбок нижняя страница - лёгкий параллакс, как в Android.
    readonly property real parallax: width * 0.25

    // Стартовый экран берём у Router'а: он же кладёт его в свой стек.
    // Не через initialItem: с ним стартовая страница на устройстве не
    // создавалась (в шапке только название приложения, пусто). push() - тот же путь, которым
    // работают все остальные переходы, плюс видно ошибку, если она есть.
    Component.onCompleted: {
        const url = Router.begin()
        if (url.toString().length === 0) {
            console.warn("NavigationHost: у Router нет стартового маршрута", Router.startRoute)
            return
        }
        host.push(url, {}, StackView.Immediate)
        if (!host.currentItem)
            console.warn("NavigationHost: стартовая страница не создалась:", url)
    }

    // Пока едет анимация - Router глушит новые команды (защита от двойных
    // нажатий и от "залипшего" курка сканера).
    Binding {
        target: Router
        property: "busy"
        value: host.busy
    }

    Connections {
        target: Router

        function onPushRequested(url, props, transition) {
            host.kind = transition
            host.push(url, props)
        }

        function onReplaceRequested(url, props, transition) {
            host.kind = transition
            host.replace(null, url, props)   // null - заменить весь стек
        }

        function onPopRequested(targetDepth, transition) {
            host.kind = transition
            if (targetDepth <= 1)
                host.pop(null)               // null - до самого первого экрана
            else if (host.depth > targetDepth)
                host.pop(host.get(targetDepth - 1, StackView.ForceLoad))
        }
    }

    // Анимации
    // Входящая страница: Slide - справа, Modal - снизу, Fade - из прозрачности.
    pushEnter: Transition {
        NumberAnimation {
            property: "x"
            from: host.kind === Router.Slide ? host.width : 0
            to: 0
            duration: host.dur
            easing.type: Easing.OutCubic
        }
        NumberAnimation {
            property: "y"
            from: host.kind === Router.Modal ? host.height : 0
            to: 0
            duration: host.dur
            easing.type: Easing.OutCubic
        }
        NumberAnimation {
            property: "opacity"
            from: host.kind === Router.Fade ? 0 : 1
            to: 1
            duration: host.dur
        }
    }

    // Страница, которая уходит вглубь: чуть сдвигается влево и притухает.
    pushExit: Transition {
        NumberAnimation {
            property: "x"
            from: 0
            to: host.kind === Router.Slide ? -host.parallax : 0
            duration: host.dur
            easing.type: Easing.OutCubic
        }
        NumberAnimation {
            property: "opacity"
            from: 1
            to: host.kind === Router.Instant ? 1 : 0
            duration: host.dur
        }
    }

    // Возврат: нижняя страница возвращается на место из своего параллакса.
    popEnter: Transition {
        NumberAnimation {
            property: "x"
            from: host.kind === Router.Slide ? -host.parallax : 0
            to: 0
            duration: host.dur
            easing.type: Easing.OutCubic
        }
        NumberAnimation {
            property: "y"
            from: 0
            to: 0
            duration: host.dur
        }
        NumberAnimation {
            property: "opacity"
            from: host.kind === Router.Instant ? 1 : 0
            to: 1
            duration: host.dur
        }
    }

    // Закрываемая страница уезжает туда, откуда пришла.
    popExit: Transition {
        NumberAnimation {
            property: "x"
            from: 0
            to: host.kind === Router.Slide ? host.width : 0
            duration: host.dur
            easing.type: Easing.InCubic
        }
        NumberAnimation {
            property: "y"
            from: 0
            to: host.kind === Router.Modal ? host.height : 0
            duration: host.dur
            easing.type: Easing.InCubic
        }
        NumberAnimation {
            property: "opacity"
            from: 1
            to: host.kind === Router.Slide || host.kind === Router.Modal ? 1 : 0
            duration: host.dur
        }
    }

    // Смена вкладки - только проявление, без сдвигов: экраны равнозначны.
    replaceEnter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: host.dur }
    }

    replaceExit: Transition {
        NumberAnimation { property: "opacity"; from: 1; to: 0; duration: host.dur }
    }
}
