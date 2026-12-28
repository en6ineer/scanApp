#include "ScanStore.h"

#include <QDateTime>
#include <QQmlEngine>

ScanStore *ScanStore::instance()
{
    static ScanStore store;
    return &store;
}

ScanStore *ScanStore::create(QQmlEngine *, QJSEngine *)
{
    ScanStore *store = instance();
    // Объект живёт в C++ - движок QML не должен его удалять.
    QJSEngine::setObjectOwnership(store, QJSEngine::CppOwnership);
    return store;
}

ScanStore::ScanStore(QObject *parent)
    : QAbstractListModel(parent)
{
    // Любая правка списка - он больше не совпадает с сохранённым файлом.
    // Ловим на уровне сигналов модели, чтобы не забыть ни одну операцию.
    connect(this, &QAbstractItemModel::dataChanged, this, &ScanStore::markModified);
    connect(this, &QAbstractItemModel::rowsInserted, this, &ScanStore::markModified);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &ScanStore::markModified);
    connect(this, &QAbstractItemModel::modelReset, this, &ScanStore::markModified);
}

QString ScanStore::fileName() const
{
    return m_fileName;
}

QString ScanStore::fileUri() const
{
    return m_fileUri;
}

bool ScanStore::saved() const
{
    return m_saved;
}

void ScanStore::setSaved(bool saved)
{
    if (m_saved == saved)
        return;
    m_saved = saved;
    Q_EMIT savedChanged();
}

void ScanStore::markModified()
{
    setSaved(false);
}

void ScanStore::setFile(const QString &name, const QString &uri)
{
    if (m_fileName != name || m_fileUri != uri) {
        m_fileName = name;
        m_fileUri = uri;
        Q_EMIT fileChanged();
    }
    setSaved(!uri.isEmpty());
}

void ScanStore::replaceAll(const QVector<Item> &items)
{
    QVector<Item> merged;
    QHash<QString, int> byCode;
    int total = 0;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();

    for (Item item : items) {
        item.code = item.code.trimmed();
        if (item.code.isEmpty() || item.qty <= 0)
            continue;
        if (item.timestamp == 0)
            item.timestamp = now;

        const auto found = byCode.constFind(item.code);
        if (found != byCode.constEnd()) {
            merged[found.value()].qty += item.qty;
        } else {
            byCode.insert(item.code, merged.size());
            merged.append(item);
        }
        total += item.qty;
    }

    beginResetModel();
    m_items = merged;
    m_totalQty = total;
    endResetModel();

    Q_EMIT changed();
}

// QAbstractListModel

int ScanStore::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

QVariant ScanStore::data(const QModelIndex &index, int role) const
{
    if (!isValidRow(index.row()))
        return {};

    const Item &item = m_items.at(index.row());
    switch (role) {
    case CodeRole:      return item.code;
    case QtyRole:       return item.qty;
    case CommentRole:   return item.comment;
    case TimestampRole: return item.timestamp;
    default:            return {};
    }
}

QHash<int, QByteArray> ScanStore::roleNames() const
{
    return {
        {CodeRole,      "code"},
        {QtyRole,       "qty"},
        {CommentRole,   "comment"},
        {TimestampRole, "timestamp"}
    };
}

// Свойства

int ScanStore::count() const
{
    return m_items.size();
}

int ScanStore::totalQty() const
{
    return m_totalQty;
}

QAbstractListModel *ScanStore::items()
{
    return this;
}

const QVector<ScanStore::Item> &ScanStore::rows() const
{
    return m_items;
}

bool ScanStore::isValidRow(int row) const
{
    return row >= 0 && row < m_items.size();
}

// Операции

int ScanStore::add(const QString &code, int qty)
{
    // Только обрезаем пробелы по краям: внутри кода может быть что угодно,
    // включая служебные символы GS1 DataMatrix.
    const QString clean = code.trimmed();
    if (clean.isEmpty())
        return -1;

    const int step = qMax(1, qty);
    const qint64 now = QDateTime::currentMSecsSinceEpoch();

    const int existing = indexOf(clean);
    if (existing >= 0) {
        Item &item = m_items[existing];
        item.qty += step;
        item.timestamp = now;
        m_totalQty += step;

        const QModelIndex idx = index(existing);
        Q_EMIT dataChanged(idx, idx, {QtyRole, TimestampRole});
        Q_EMIT changed();
        Q_EMIT added(existing, clean, item.qty);
        return existing;
    }

    Item item;
    item.code = clean;
    item.qty = step;
    item.timestamp = now;

    // Новое - наверх: оператор видит последний скан без прокрутки.
    beginInsertRows(QModelIndex(), 0, 0);
    m_items.prepend(item);
    endInsertRows();

    m_totalQty += step;
    Q_EMIT changed();
    Q_EMIT added(0, clean, item.qty);
    return 0;
}

int ScanStore::indexOf(const QString &code) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).code == code)
            return i;
    }
    return -1;
}

void ScanStore::setQty(int row, int qty)
{
    if (!isValidRow(row))
        return;

    if (qty <= 0) {
        removeAt(row);
        return;
    }

    Item &item = m_items[row];
    if (item.qty == qty)
        return;

    m_totalQty += qty - item.qty;
    item.qty = qty;

    const QModelIndex idx = index(row);
    Q_EMIT dataChanged(idx, idx, {QtyRole});
    Q_EMIT changed();
}

int ScanStore::update(int row, const QString &code, int qty)
{
    if (!isValidRow(row))
        return -1;

    const QString clean = code.trimmed();
    if (clean.isEmpty() || qty <= 0) {
        removeAt(row);
        return -1;
    }

    // Код поменяли на уже существующий - сливаем в ту строку.
    const int other = indexOf(clean);
    if (other >= 0 && other != row) {
        const int merged = m_items.at(other).qty + qty;
        removeAt(row);
        const int target = other > row ? other - 1 : other;
        setQty(target, merged);
        return target;
    }

    Item &item = m_items[row];
    QList<int> roles;
    if (item.code != clean) {
        item.code = clean;
        roles << CodeRole;
    }
    if (item.qty != qty) {
        m_totalQty += qty - item.qty;
        item.qty = qty;
        roles << QtyRole;
    }
    if (roles.isEmpty())
        return row;

    const QModelIndex idx = index(row);
    Q_EMIT dataChanged(idx, idx, roles);
    Q_EMIT changed();
    return row;
}

void ScanStore::setComment(int row, const QString &comment)
{
    if (!isValidRow(row) || m_items.at(row).comment == comment)
        return;

    m_items[row].comment = comment;
    const QModelIndex idx = index(row);
    Q_EMIT dataChanged(idx, idx, {CommentRole});
}

void ScanStore::removeAt(int row)
{
    if (!isValidRow(row))
        return;

    beginRemoveRows(QModelIndex(), row, row);
    m_totalQty -= m_items.at(row).qty;
    m_items.remove(row);
    endRemoveRows();

    Q_EMIT changed();
}

void ScanStore::clear()
{
    if (m_items.isEmpty()) {
        setFile(QString(), QString());
        return;
    }

    beginResetModel();
    m_items.clear();
    m_totalQty = 0;
    endResetModel();

    Q_EMIT changed();
    // Пустой список - это уже новый список, старый файл к нему не относится.
    setFile(QString(), QString());
}

QVariantMap ScanStore::get(int row) const
{
    if (!isValidRow(row))
        return {};

    const Item &item = m_items.at(row);
    return {
        {QStringLiteral("code"),      item.code},
        {QStringLiteral("qty"),       item.qty},
        {QStringLiteral("comment"),   item.comment},
        {QStringLiteral("timestamp"), item.timestamp}
    };
}
