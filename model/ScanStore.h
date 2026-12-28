#pragma once

#include <QAbstractListModel>
#include <QHash>
#include <QQmlEngine>
#include <QVariantMap>
#include <QVector>

// Список отсканированных кодов. Новые записи кладутся наверх
class ScanStore : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Сколько разных кодов набрано.
    Q_PROPERTY(int count READ count NOTIFY changed FINAL)
    // Сумма количеств по всем записям.
    Q_PROPERTY(int totalQty READ totalQty NOTIFY changed FINAL)
    // Сама модель для ListView. Отдаём себя же - чтобы в QML читалось
    // привычно: `model: ScanStore.items`.
    Q_PROPERTY(QAbstractListModel *items READ items CONSTANT FINAL)
    // Файл, к которому привязан текущий список: из него открыли или в него
    // уже сохраняли. "Сохранить" перезаписывает именно его. Пусто - список
    // новый, при сохранении будет создан новый файл.
    Q_PROPERTY(QString fileName READ fileName NOTIFY fileChanged FINAL)
    Q_PROPERTY(QString fileUri READ fileUri NOTIFY fileChanged FINAL)
    // Всё сохранено: список привязан к файлу и после сохранения/открытия не
    // менялся. Пока true - сохранять нечего, кнопка "Сохранить" неактивна.
    // Любая правка списка сбрасывает флаг сама.
    Q_PROPERTY(bool saved READ saved NOTIFY savedChanged FINAL)

public:
    // Одна строка списка.
    struct Item {
        QString code;
        int qty = 1;
        QString comment;
        qint64 timestamp = 0;  // мс с эпохи, для QML это обычный Date
    };

    enum Roles {
        CodeRole = Qt::UserRole + 1,
        QtyRole,
        CommentRole,
        TimestampRole
    };
    Q_ENUM(Roles)

    // Синглтон: один на процесс. QML получает тот же объект через create().
    static ScanStore *instance();
    static ScanStore *create(QQmlEngine *, QJSEngine *);

    // QAbstractListModel
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const;
    int totalQty() const;
    QAbstractListModel *items();

    // Для C++-потребителей (выгрузка в CSV/JSON).
    const QVector<Item> &rows() const;

    QString fileName() const;
    QString fileUri() const;
    bool saved() const;
    // Список только что сохранён в этот файл или открыт из него.
    // Зовут FileExporter и FileImporter.
    void setFile(const QString &name, const QString &uri);
    // Заменить весь список (открытие файла). Одинаковые коды сливаются.
    void replaceAll(const QVector<Item> &items);

    // API для QML

    // Добавить код. Если такой код уже есть - увеличиваем количество.
    // Возвращает индекс записи или -1, если код пустой.
    Q_INVOKABLE int add(const QString &code, int qty = 1);

    Q_INVOKABLE int indexOf(const QString &code) const;
    // qty <= 0 - строка удаляется.
    Q_INVOKABLE void setQty(int row, int qty);
    Q_INVOKABLE void setComment(int row, const QString &comment);
    // Правка позиции со страницы редактирования: новый код и количество.
    // Если такой код уже есть в другой строке - строки сливаются (количества
    // складываются). qty <= 0 или пустой код - строка удаляется.
    // Возвращает итоговый индекс записи или -1, если её больше нет.
    Q_INVOKABLE int update(int row, const QString &code, int qty);
    Q_INVOKABLE void removeAt(int row);
    Q_INVOKABLE void clear();
    // Строка целиком - удобно для диалогов: { code, qty, comment, timestamp }.
    Q_INVOKABLE QVariantMap get(int row) const;

Q_SIGNALS:
    // count/totalQty изменились.
    void changed();
    // Код добавлен или увеличено количество - для подсветки/звука.
    void added(int row, const QString &code, int qty);
    void savedChanged();
    void fileChanged();

private:
    explicit ScanStore(QObject *parent = nullptr);

    bool isValidRow(int row) const;

    void markModified();
    void setSaved(bool saved);

    QVector<Item> m_items;
    int m_totalQty = 0;
    QString m_fileName;
    QString m_fileUri;
    bool m_saved = false;
};
