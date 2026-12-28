#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QSettings>
#include <QString>

// Настройки приложения, пишутся в QSettings сразу при изменении
class AppSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Список
    // Показывать колонку "Количество" в списке и в выгрузке.
    Q_PROPERTY(bool qtyColumnEnabled READ qtyColumnEnabled WRITE setQtyColumnEnabled NOTIFY qtyColumnEnabledChanged FINAL)
    // Спрашивать количество сразу после скана (иначе ставится 1).
    Q_PROPERTY(bool askQtyOnScan READ askQtyOnScan WRITE setAskQtyOnScan NOTIFY askQtyOnScanChanged FINAL)

    // Приём кодов от службы сканирования ТСД (broadcast)
    // Имена системных сообщений, на которые подписываемся. Несколько -
    // через перевод строки: разные производители рассылают разные.
    Q_PROPERTY(QString broadcastActions READ broadcastActions WRITE setBroadcastActions NOTIFY broadcastChanged FINAL)
    // Ключ, под которым служба кладёт код внутрь сообщения.
    Q_PROPERTY(QString broadcastKey READ broadcastKey WRITE setBroadcastKey NOTIFY broadcastChanged FINAL)

    // Выгрузка по HTTP(S)
    Q_PROPERTY(QString httpUrl READ httpUrl WRITE setHttpUrl NOTIFY httpUrlChanged FINAL)
    Q_PROPERTY(QString httpLogin READ httpLogin WRITE setHttpLogin NOTIFY httpLoginChanged FINAL)
    Q_PROPERTY(QString httpPassword READ httpPassword WRITE setHttpPassword NOTIFY httpPasswordChanged FINAL)
    // Самоподписанные сертификаты на локальных серверах 1С - обычное дело.
    Q_PROPERTY(bool ignoreSslErrors READ ignoreSslErrors WRITE setIgnoreSslErrors NOTIFY ignoreSslErrorsChanged FINAL)
    // Очищать список после удачной отправки.
    Q_PROPERTY(bool clearAfterSend READ clearAfterSend WRITE setClearAfterSend NOTIFY clearAfterSendChanged FINAL)

    // Сохранение в файл
    // Формат файла: "csv" или "json".
    Q_PROPERTY(QString exportFormat READ exportFormat WRITE setExportFormat NOTIFY exportFormatChanged FINAL)
    // Папка, выбранная оператором (content://... на Android, file://... на
    // десктопе). Пусто - папка выбирается автоматически (см. FileExporter).
    Q_PROPERTY(QString exportFolder READ exportFolder WRITE setExportFolder NOTIFY exportFolderChanged FINAL)
    // Начало имени файла, к нему дописывается дата и время сохранения.
    Q_PROPERTY(QString fileNamePrefix READ fileNamePrefix WRITE setFileNamePrefix NOTIFY fileNamePrefixChanged FINAL)
    // Разделитель CSV: ";" для русского Excel, "," для остальных.
    Q_PROPERTY(QString csvSeparator READ csvSeparator WRITE setCsvSeparator NOTIFY csvSeparatorChanged FINAL)

public:
    static AppSettings *instance();
    static AppSettings *create(QQmlEngine *, QJSEngine *);

    bool qtyColumnEnabled() const;
    void setQtyColumnEnabled(bool on);

    bool askQtyOnScan() const;
    void setAskQtyOnScan(bool on);

    QString broadcastActions() const;
    void setBroadcastActions(const QString &actions);

    QString broadcastKey() const;
    void setBroadcastKey(const QString &key);

    QString httpUrl() const;
    void setHttpUrl(const QString &url);

    QString httpLogin() const;
    void setHttpLogin(const QString &login);

    QString httpPassword() const;
    void setHttpPassword(const QString &password);

    bool ignoreSslErrors() const;
    void setIgnoreSslErrors(bool on);

    bool clearAfterSend() const;
    void setClearAfterSend(bool on);

    QString exportFormat() const;
    void setExportFormat(const QString &format);

    QString exportFolder() const;
    void setExportFolder(const QString &folder);

    QString fileNamePrefix() const;
    void setFileNamePrefix(const QString &prefix);
    // Имя по умолчанию - "Штрихкоды".
    Q_INVOKABLE QString defaultFileNamePrefix() const;

    QString csvSeparator() const;
    void setCsvSeparator(const QString &separator);

    // Вернуть заводские значения broadcast (кнопка в настройках).
    Q_INVOKABLE void resetBroadcast();
    // Значения по умолчанию - чтобы страница настроек могла их показать.
    Q_INVOKABLE QString defaultBroadcastActions() const;
    Q_INVOKABLE QString defaultBroadcastKey() const;

Q_SIGNALS:
    void qtyColumnEnabledChanged();
    void askQtyOnScanChanged();
    void broadcastChanged();
    void httpUrlChanged();
    void httpLoginChanged();
    void httpPasswordChanged();
    void ignoreSslErrorsChanged();
    void clearAfterSendChanged();
    void exportFormatChanged();
    void exportFolderChanged();
    void fileNamePrefixChanged();
    void csvSeparatorChanged();

private:
    explicit AppSettings(QObject *parent = nullptr);

    void store(const QString &key, const QVariant &value);

    QSettings m_settings;

    bool m_qtyColumnEnabled = true;
    bool m_askQtyOnScan = false;
    QString m_broadcastActions;
    QString m_broadcastKey;
    QString m_httpUrl;
    QString m_httpLogin;
    QString m_httpPassword;
    bool m_ignoreSslErrors = true;
    bool m_clearAfterSend = false;
    QString m_exportFormat = QStringLiteral("csv");
    QString m_exportFolder;
    QString m_fileNamePrefix;
    QString m_csvSeparator = QStringLiteral(";");
};
