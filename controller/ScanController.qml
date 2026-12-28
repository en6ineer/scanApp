pragma Singleton

import QtQuick
import NewQTScanApp

// CONTROLLER. Приём кода откуда угодно -> запись в модель.
//
// Источники: служба сканирования ТСД (broadcast, controller/ScanBroadcast),
// сканер в режиме keyboard-wedge (печатает код в поле с фокусом), ручной ввод.
// Ограничений на содержимое нет: 1D, QR, DataMatrix, GS1. Отклоняем только
// пустую строку и мгновенный повтор (сканеры дублируют код).
QtObject {
    id: root

    property string lastCode: ""

    // Защита от дребезга.
    property int duplicateGuardMs: 300

    property double _lastAcceptedAt: 0

    signal accepted(string code)
    signal rejected(string code, string reason)

    // Главная точка входа. Возвращает true, если код принят.
    function submit(rawCode) {
        // trim убирает CR/LF, которые дописывает сканер; внутри кода не трогаем.
        const code = String(rawCode).trim()

        if (code.length === 0) {
            root.rejected(code, qsTr("пустой код"))
            return false
        }

        const now = Date.now()
        if (code === lastCode && (now - _lastAcceptedAt) < duplicateGuardMs) {
            root.rejected(code, qsTr("повтор"))
            return false
        }

        ScanStore.add(code)
        lastCode = code
        _lastAcceptedAt = now
        root.accepted(code)

        if (AppSettings.askQtyOnScan)
            edit(code)

        return true
    }

    // Открыть страницу редактирования позиции (код + количество).
    // Индекс ищем по коду в момент возврата: за время редактирования список
    // мог поехать. Пока страница открыта, коды от сканера идут в её поле,
    // а не в список (см. AppShell.qml).
    function edit(code) {
        const row = ScanStore.indexOf(code)
        if (row < 0)
            return

        Router.push("qty", { code: code, qty: ScanStore.get(row).qty }, function(result) {
            if (!result)
                return  // "Отмена"
            const target = ScanStore.indexOf(code)
            if (target >= 0)
                ScanStore.update(target, result.code, result.qty)
        })
    }

    // Добавить код руками - та же страница, только с пустым полем.
    function addManual() {
        Router.push("qty", { code: "", qty: 1, isNew: true }, function(result) {
            if (!result || String(result.code).trim().length === 0 || result.qty <= 0)
                return
            ScanStore.add(result.code, result.qty)
            root.lastCode = String(result.code).trim()
            root.accepted(root.lastCode)
        })
    }

    function clearAll() {
        ScanStore.clear()
        lastCode = ""
    }
}
