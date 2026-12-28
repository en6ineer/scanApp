#include "HttpSender.h"

#include "AppSettings.h"
#include "ScanStore.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QQmlEngine>
#include <QSslConfiguration>
#include <QSslError>
#include <QSslSocket>
#include <QUrl>

namespace {
Q_LOGGING_CATEGORY(lcHttp, "app.http")
}  // namespace

HttpSender *HttpSender::instance()
{
    static HttpSender sender;
    return &sender;
}

HttpSender *HttpSender::create(QQmlEngine *, QJSEngine *)
{
    HttpSender *sender = instance();
    QJSEngine::setObjectOwnership(sender, QJSEngine::CppOwnership);
    return sender;
}

HttpSender::HttpSender(QObject *parent)
    : QObject(parent)
    , m_network(new QNetworkAccessManager(this))
{
    connect(m_network, &QNetworkAccessManager::finished, this, &HttpSender::onReplyFinished);

    // canSend зависит от адреса в настройках и от наполнения списка.
    connect(AppSettings::instance(), &AppSettings::httpUrlChanged, this, &HttpSender::canSendChanged);
    connect(ScanStore::instance(), &ScanStore::changed, this, &HttpSender::canSendChanged);
}

bool HttpSender::busy() const
{
    return m_busy;
}

void HttpSender::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    Q_EMIT busyChanged();
    Q_EMIT canSendChanged();
}

QString HttpSender::lastResponse() const
{
    return m_lastResponse;
}

void HttpSender::setLastResponse(const QString &response)
{
    if (m_lastResponse == response)
        return;
    m_lastResponse = response;
    Q_EMIT lastResponseChanged();
}

bool HttpSender::canSend() const
{
    return !m_busy
           && !AppSettings::instance()->httpUrl().trimmed().isEmpty()
           && !ScanStore::instance()->rows().isEmpty();
}

QByteArray HttpSender::basicAuth(const QString &login, const QString &password)
{
    const QByteArray credentials = (login + QLatin1Char(':') + password).toUtf8();
    return QByteArrayLiteral("Basic ") + credentials.toBase64();
}

QByteArray HttpSender::buildPayload(bool indented)
{
    QJsonArray array;
    for (const ScanStore::Item &item : ScanStore::instance()->rows()) {
        QJsonObject object;
        object[QStringLiteral("barcode")] = item.code;
        object[QStringLiteral("quantity")] = item.qty;
        object[QStringLiteral("comment")] = item.comment;
        array.append(object);
    }
    return QJsonDocument(array).toJson(indented ? QJsonDocument::Indented : QJsonDocument::Compact);
}

QString HttpSender::previewJson() const
{
    return QString::fromUtf8(buildPayload(true));
}

void HttpSender::send()
{
    if (m_busy)
        return;

    const AppSettings *settings = AppSettings::instance();
    const QUrl url(settings->httpUrl().trimmed());

    if (!url.isValid() || url.scheme().isEmpty()) {
        const QString message = tr("Неверный адрес сервера — проверьте настройки");
        setLastResponse(message);
        Q_EMIT finished(false, message);
        return;
    }
    if (ScanStore::instance()->rows().isEmpty()) {
        const QString message = tr("Список пуст — отправлять нечего");
        setLastResponse(message);
        Q_EMIT finished(false, message);
        return;
    }

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));

    if (!settings->httpLogin().isEmpty())
        request.setRawHeader(QByteArrayLiteral("Authorization"),
                             basicAuth(settings->httpLogin(), settings->httpPassword()));

    // Самоподписанный сертификат на сервере внутри склада - обычная история.
    // Протокол не фиксируем: пусть Qt договорится о самом свежем.
    if (settings->ignoreSslErrors()) {
        QSslConfiguration ssl = QSslConfiguration::defaultConfiguration();
        ssl.setPeerVerifyMode(QSslSocket::VerifyNone);
        request.setSslConfiguration(ssl);
    }

    setBusy(true);
    QNetworkReply *reply = m_network->post(request, buildPayload());

    if (settings->ignoreSslErrors()) {
        connect(reply, &QNetworkReply::sslErrors, reply, [reply](const QList<QSslError> &errors) {
            for (const QSslError &error : errors)
                qCWarning(lcHttp) << "ошибка SSL проигнорирована:" << error.errorString();
            reply->ignoreSslErrors(errors);
        });
    }
}

void HttpSender::onReplyFinished(QNetworkReply *reply)
{
    setBusy(false);

    const bool ok = reply->error() == QNetworkReply::NoError;
    const QString body = QString::fromUtf8(reply->readAll()).trimmed();

    if (ok) {
        setLastResponse(body);
        // Сервер мог ответить пустым телом - для оператора это всё равно успех.
        Q_EMIT finished(true, body.isEmpty() ? tr("Отправлено") : tr("Отправлено: %1").arg(body));

        if (AppSettings::instance()->clearAfterSend())
            ScanStore::instance()->clear();
    } else {
        const QString message = tr("Ошибка отправки: %1").arg(reply->errorString());
        setLastResponse(body.isEmpty() ? message : message + QLatin1Char('\n') + body);
        qCWarning(lcHttp) << message << body;
        Q_EMIT finished(false, message);
    }

    reply->deleteLater();
}
