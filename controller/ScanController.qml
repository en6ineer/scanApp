pragma Singleton

import QtQuick
import NewQTScanApp

// CONTROLLER. Приём кода откуда угодно (аппаратный сканер ТСД, камера, ручной
// ввод) -> валидация -> запись в модель. View сюда только шлёт "сырую" строку.
QtObject {
    id: root

    // Последний успешно принятый код — для индикации на экране.
    property string lastCode: ""
    property string lastSymbology: ""

    // Защита от дребезга: аппаратные сканеры иногда отдают код дважды подряд.
    property int duplicateGuardMs: 300

    property double _lastAcceptedAt: 0

    signal accepted(string code, string symbology)
    signal rejected(string code, string reason)

    // Главная точка входа. Возвращает true, если код принят.
    function submit(rawCode, symbology) {
        const code = String(rawCode).trim()

        if (code.length === 0) {
            root.rejected(code, "пустой код")
            return false
        }
        if (code.length < 4) {
            root.rejected(code, "слишком короткий код")
            return false
        }

        const now = Date.now()
        if (code === lastCode && (now - _lastAcceptedAt) < duplicateGuardMs) {
            root.rejected(code, "повтор")
            return false
        }

        const kind = symbology && symbology.length > 0 ? symbology : guessSymbology(code)

        ScanStore.add(code, kind)
        lastCode = code
        lastSymbology = kind
        _lastAcceptedAt = now
        root.accepted(code, kind)
        return true
    }

    // Грубое определение типа кода по длине/составу.
    // Когда подключим настоящий декодер — заменить на его результат.
    function guessSymbology(code) {
        if (/^\d{13}$/.test(code)) return "EAN-13"
        if (/^\d{8}$/.test(code))  return "EAN-8"
        if (/^\d{12}$/.test(code)) return "UPC-A"
        if (/^\d+$/.test(code))    return "NUMERIC"
        return "CODE-128"
    }

    function clearAll() {
        ScanStore.clear()
        lastCode = ""
        lastSymbology = ""
    }
}
