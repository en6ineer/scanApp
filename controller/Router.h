#pragma once

#include <QHash>
#include <QJSValue>
#include <QObject>
#include <QQmlEngine>
#include <QStringList>
#include <QUrl>
#include <QVariantMap>
#include <QVector>

class QJSEngine;

// Навигация по страницам. Хранит стек экранов, а показывает их
// и рисует анимацию NavigationHost.qml
class Router : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Имя маршрута, который сейчас на экране ("" - стек пуст).
    Q_PROPERTY(QString currentRoute READ currentRoute NOTIFY stackChanged FINAL)
    // Сколько экранов в стеке.
    Q_PROPERTY(int depth READ depth NOTIFY stackChanged FINAL)
    // Есть ли куда возвращаться (для стрелки "‹" и аппаратной кнопки "Назад").
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY stackChanged FINAL)
    // Список зарегистрированных маршрутов - удобно для отладки.
    Q_PROPERTY(QStringList routeNames READ routeNames NOTIFY routesChanged FINAL)
    // С какого маршрута стартует приложение.
    Q_PROPERTY(QString startRoute READ startRoute WRITE setStartRoute NOTIFY startRouteChanged FINAL)
    // Идёт ли анимация перехода. NavigationHost биндит сюда StackView.busy.
    // Пока true - все команды навигации отбрасываются: защита от "дребезга"
    // пальца и от двойного срабатывания кнопок ТСД.
    Q_PROPERTY(bool busy READ busy WRITE setBusy NOTIFY busyChanged FINAL)
    // Настройки анимации. На слабых ТСД анимацию можно выключить целиком.
    Q_PROPERTY(bool animationsEnabled READ animationsEnabled WRITE setAnimationsEnabled NOTIFY animationsEnabledChanged FINAL)
    Q_PROPERTY(int durationMs READ durationMs WRITE setDurationMs NOTIFY durationMsChanged FINAL)

public:
    // Вид анимации перехода. Задаётся на маршруте: как экран "въезжает".
    enum Transition {
        Slide = 0,  // сдвиг сбоку - переход вглубь (карточка товара, детали)
        Fade,       // проявление - смена вкладки, равнозначные экраны
        Modal,      // выезд снизу - диалог/ввод количества
        Instant     // без анимации
    };
    Q_ENUM(Transition)

    explicit Router(QObject *parent = nullptr);

    QString currentRoute() const;
    int depth() const;
    bool canGoBack() const;
    QStringList routeNames() const;

    QString startRoute() const;
    void setStartRoute(const QString &name);

    bool busy() const;
    void setBusy(bool busy);

    bool animationsEnabled() const;
    void setAnimationsEnabled(bool enabled);

    int durationMs() const;
    void setDurationMs(int ms);

    // API для QML

    // Регистрация маршрута на лету (например, для экранов из importedcontent).
    // path - либо путь внутри QML-модуля ("view/pages/MyPage.qml"),
    // либо готовый URL ("qrc:/...", "file:///...").
    Q_INVOKABLE void registerRoute(const QString &name,
                                   const QString &path,
                                   Router::Transition transition = Router::Slide);

    // URL страницы по имени маршрута; пустой URL - маршрут не найден.
    Q_INVOKABLE QUrl urlFor(const QString &name) const;

    // Вызывается один раз хостом: кладёт стартовый экран в стек и отдаёт его URL.
    Q_INVOKABLE QUrl begin();

    // Открыть экран поверх текущего (с возвратом назад).
    // onResult - необязательный JS-колбэк: вызовется, когда открытый экран
    // закроется через Router.back(значение). Аналог startActivityForResult.
    //   Router.push("qty", { code: "123" }, function(qty) { ... })
    Q_INVOKABLE bool push(const QString &name,
                          const QVariantMap &props = {},
                          const QJSValue &onResult = QJSValue());

    // Заменить весь стек одним экраном - для нижних вкладок. Без истории.
    Q_INVOKABLE bool replace(const QString &name, const QVariantMap &props = {});

    // Закрыть текущий экран. result уедет в onResult того, кто его открывал
    // (любое JS-значение: число, строка, объект - или ничего).
    Q_INVOKABLE bool back(const QJSValue &result = QJSValue());

    // Вернуться к уже открытому экрану, закрыв всё, что выше него.
    Q_INVOKABLE bool popTo(const QString &name);

    // Вернуться на самый первый экран стека.
    Q_INVOKABLE bool home();

    // Есть ли такой маршрут в стеке (например, чтобы не открыть его дважды).
    Q_INVOKABLE bool isInStack(const QString &name) const;

Q_SIGNALS:
    // ── Команды хосту (view/NavigationHost.qml). Больше их никто не слушает.
    void pushRequested(const QUrl &url, const QVariantMap &props, Router::Transition transition);
    void replaceRequested(const QUrl &url, const QVariantMap &props, Router::Transition transition);
    // targetDepth - сколько экранов должно остаться в стеке после pop.
    void popRequested(int targetDepth, Router::Transition transition);

    // Уведомления для UI
    void stackChanged();
    void routesChanged();
    void startRouteChanged();
    void busyChanged();
    void animationsEnabledChanged();
    void durationMsChanged();
    void navigationFailed(const QString &route, const QString &reason);
    // Стек опустел до одного экрана, а пользователь снова жмёт "Назад".
    // AppShell может показать "Нажмите ещё раз для выхода" и свернуть приложение.
    void backAtRoot();

private:
    struct Route {
        QUrl url;
        Transition transition = Slide;
    };

    // Один экран в стеке.
    struct Entry {
        QString name;
        QUrl url;
        Transition transition = Slide;
        QJSValue onResult;  // колбэк того, кто открыл этот экран
    };

    void registerDefaultRoutes();
    // Общая проверка перед любой командой: занят / маршрут известен.
    bool canNavigate(const QString &name, Route *route);
    // Отдать результат тому, кто открывал экран.
    void deliverResult(Entry &entry, const QJSValue &result = QJSValue());

    QHash<QString, Route> m_routes;
    QVector<Entry> m_stack;
    QString m_startRoute = QStringLiteral("home");
    bool m_busy = false;
    bool m_animationsEnabled = true;
    int m_durationMs = 200;  // быстро: оператор ТСД не должен ждать анимацию
};
