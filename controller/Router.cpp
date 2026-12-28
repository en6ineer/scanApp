#include "Router.h"

#include <QLoggingCategory>

namespace {
// Корень QML-модуля в ресурсах. qt_add_qml_module кладёт файлы сюда,
// поэтому путь маршрута пишем коротко: "view/pages/HomePage.qml".
constexpr auto kModuleRoot = "qrc:/qt/qml/NewQTScanApp/";

Q_LOGGING_CATEGORY(lcRouter, "app.router")
}  // namespace

Router::Router(QObject *parent)
    : QObject(parent)
{
    registerDefaultRoutes();
}

// Маршруты: имя, путь к qml, анимация
void Router::registerDefaultRoutes()
{
    registerRoute(QStringLiteral("home"),    QStringLiteral("view/pages/HomePage.qml"),    Fade);
    registerRoute(QStringLiteral("history"), QStringLiteral("view/pages/HistoryPage.qml"), Fade);
    registerRoute(QStringLiteral("settings"), QStringLiteral("view/pages/SettingsPage.qml"), Fade);
    // Открытие сохранённого списка из файла - вглубь, с кнопкой "назад".
    registerRoute(QStringLiteral("files"),   QStringLiteral("view/pages/FilesPage.qml"),    Slide);
    // Редактирование позиции (код + количество) - выезжает снизу поверх
    // списка, как диалог.
    registerRoute(QStringLiteral("qty"),     QStringLiteral("view/pages/QtyPage.qml"),      Modal);
}

void Router::registerRoute(const QString &name, const QString &path, Router::Transition transition)
{
    Route route;
    // Готовый URL пропускаем как есть, короткий путь достраиваем до модуля.
    route.url = (path.startsWith(QStringLiteral("qrc:")) || path.contains(QStringLiteral("://")))
                    ? QUrl(path)
                    : QUrl(QLatin1String(kModuleRoot) + path);
    route.transition = transition;

    m_routes.insert(name, route);
    Q_EMIT routesChanged();
}

// Свойства

QString Router::currentRoute() const
{
    return m_stack.isEmpty() ? QString() : m_stack.last().name;
}

int Router::depth() const
{
    return m_stack.size();
}

bool Router::canGoBack() const
{
    return m_stack.size() > 1;
}

QStringList Router::routeNames() const
{
    QStringList names = m_routes.keys();
    names.sort();
    return names;
}

QString Router::startRoute() const
{
    return m_startRoute;
}

void Router::setStartRoute(const QString &name)
{
    if (m_startRoute == name)
        return;
    m_startRoute = name;
    Q_EMIT startRouteChanged();
}

bool Router::busy() const
{
    return m_busy;
}

void Router::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    Q_EMIT busyChanged();
}

bool Router::animationsEnabled() const
{
    return m_animationsEnabled;
}

void Router::setAnimationsEnabled(bool enabled)
{
    if (m_animationsEnabled == enabled)
        return;
    m_animationsEnabled = enabled;
    Q_EMIT animationsEnabledChanged();
}

int Router::durationMs() const
{
    return m_durationMs;
}

void Router::setDurationMs(int ms)
{
    if (m_durationMs == ms)
        return;
    m_durationMs = qMax(0, ms);
    Q_EMIT durationMsChanged();
}

// Навигация

QUrl Router::urlFor(const QString &name) const
{
    return m_routes.value(name).url;
}

QUrl Router::begin()
{
    // Хост создаётся один раз; повторный вызов - признак ошибки в QML.
    if (!m_stack.isEmpty()) {
        qCWarning(lcRouter) << "begin() вызван повторно, стек уже не пуст";
        return m_stack.first().url;
    }

    const Route route = m_routes.value(m_startRoute);
    if (route.url.isEmpty()) {
        Q_EMIT navigationFailed(m_startRoute, QStringLiteral("unknown route"));
        return {};
    }

    m_stack.append(Entry{m_startRoute, route.url, route.transition, QJSValue()});
    Q_EMIT stackChanged();
    return route.url;
}

// Общая проверка перед push/replace: не заняты ли анимацией и знаем ли маршрут.
bool Router::canNavigate(const QString &name, Route *route)
{
    if (m_busy) {
        // Не ошибка: оператор просто нажал дважды, пока ехала анимация.
        qCDebug(lcRouter) << "переход в" << name << "отброшен: идёт анимация";
        return false;
    }
    if (!m_routes.contains(name)) {
        qCWarning(lcRouter) << "неизвестный маршрут" << name;
        Q_EMIT navigationFailed(name, QStringLiteral("unknown route"));
        return false;
    }
    *route = m_routes.value(name);
    return true;
}

bool Router::push(const QString &name, const QVariantMap &props, const QJSValue &onResult)
{
    Route route;
    if (!canNavigate(name, &route))
        return false;

    m_stack.append(Entry{name, route.url, route.transition, onResult});
    Q_EMIT pushRequested(route.url, props, route.transition);
    Q_EMIT stackChanged();
    return true;
}

bool Router::replace(const QString &name, const QVariantMap &props)
{
    Route route;
    if (!canNavigate(name, &route))
        return false;

    // Уже на этом экране - ничего не делаем (двойное нажатие по вкладке).
    if (currentRoute() == name)
        return false;

    // Экраны, которые закрываем без ответа, всё равно должны получить свой
    // колбэк - иначе вызывающая сторона будет ждать результата вечно.
    for (int i = m_stack.size() - 1; i >= 0; --i)
        deliverResult(m_stack[i]);
    m_stack.clear();

    m_stack.append(Entry{name, route.url, route.transition, QJSValue()});
    // Смена вкладки - всегда мягкое проявление, без "ухода вглубь".
    Q_EMIT replaceRequested(route.url, props, Fade);
    Q_EMIT stackChanged();
    return true;
}

bool Router::back(const QJSValue &result)
{
    if (m_busy)
        return false;

    if (m_stack.size() <= 1) {
        Q_EMIT backAtRoot();  // дальше решает AppShell (свернуть/выйти)
        return false;
    }

    Entry closing = m_stack.takeLast();
    // Анимация закрытия - зеркало той, с которой экран открывался.
    Q_EMIT popRequested(m_stack.size(), closing.transition);
    Q_EMIT stackChanged();
    deliverResult(closing, result);
    return true;
}

bool Router::popTo(const QString &name)
{
    if (m_busy)
        return false;

    const int index = [this, &name] {
        for (int i = m_stack.size() - 1; i >= 0; --i)
            if (m_stack[i].name == name)
                return i;
        return -1;
    }();

    if (index < 0) {
        Q_EMIT navigationFailed(name, QStringLiteral("route is not in stack"));
        return false;
    }
    if (index == m_stack.size() - 1)
        return false;  // уже на нём

    const Transition transition = m_stack.last().transition;
    while (m_stack.size() > index + 1) {
        Entry closing = m_stack.takeLast();
        deliverResult(closing);
    }

    Q_EMIT popRequested(m_stack.size(), transition);
    Q_EMIT stackChanged();
    return true;
}

bool Router::home()
{
    if (m_stack.isEmpty())
        return false;
    return popTo(m_stack.first().name);
}

bool Router::isInStack(const QString &name) const
{
    for (const Entry &entry : m_stack)
        if (entry.name == name)
            return true;
    return false;
}

// Вызов JS-колбэка результата. Колбэк одноразовый - сразу обнуляем,
// чтобы он не выстрелил второй раз при повторном закрытии.
void Router::deliverResult(Entry &entry, const QJSValue &result)
{
    if (!entry.onResult.isCallable())
        return;

    QJSValue callback = entry.onResult;
    entry.onResult = QJSValue();

    const QJSValue reply = callback.call(QJSValueList{result});
    if (reply.isError())
        qCWarning(lcRouter) << "ошибка в колбэке результата:" << reply.toString();
}
