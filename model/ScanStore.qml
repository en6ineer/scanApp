pragma Singleton

import QtQuick

// MODEL. Хранилище отсканированных кодов.
// Здесь только данные и операции над ними — никакого UI и никакой логики ввода.
// Когда понадобится БД (SQLite) или обмен с сервером — реализация меняется здесь,
// а View и Controller не трогаются.
QtObject {
    id: root

    // Записи: { code, symbology, qty, timestamp }
    readonly property ListModel items: ListModel {}

    readonly property int count: items.count

    // Суммарное количество единиц товара по всем записям.
    // Поддерживается вручную: ListModel не уведомляет об изменении полей.
    property int totalQty: 0

    // Добавить код. Если такой код уже есть — увеличиваем количество.
    // Возвращает индекс записи.
    function add(code, symbology) {
        const clean = String(code).trim()
        if (clean.length === 0)
            return -1

        const existing = indexOf(clean)
        if (existing >= 0) {
            items.setProperty(existing, "qty", items.get(existing).qty + 1)
            items.setProperty(existing, "timestamp", Date.now())
            totalQty += 1
            return existing
        }

        items.insert(0, {
            code: clean,
            symbology: symbology ? String(symbology) : "UNKNOWN",
            qty: 1,
            timestamp: Date.now()
        })
        totalQty += 1
        return 0
    }

    function indexOf(code) {
        for (let i = 0; i < items.count; ++i) {
            if (items.get(i).code === code)
                return i
        }
        return -1
    }

    function setQty(index, qty) {
        if (index < 0 || index >= items.count)
            return
        if (qty <= 0) {
            removeAt(index)
        } else {
            totalQty += qty - items.get(index).qty
            items.setProperty(index, "qty", qty)
        }
    }

    function removeAt(index) {
        if (index < 0 || index >= items.count)
            return
        totalQty -= items.get(index).qty
        items.remove(index)
    }

    function clear() {
        items.clear()
        totalQty = 0
    }
}
