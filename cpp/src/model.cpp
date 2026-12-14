#include "model.h"
#include "theme.h"

#include <QGuiApplication>
#include <QFont>
#include <QStringList>
#include <QStringListModel>
#include <algorithm>
#include <cmath>

namespace {
int arraySize(const JObjectPtr& object, const QString& key) {
    if (!object) return 0;
    const JValue* value = object->get(key);
    return value && value->isArray() ? value->items().size() : 0;
}

QString favoriteChannelId(qlonglong tpIndex, qlonglong sid) {
    return QStringLiteral("%1-%2").arg(tpIndex).arg(sid);
}

QString favoriteChannelId(const JObjectPtr& channel) {
    if (!channel) return {};
    const qlonglong tpIndex = channel->integer("TPIndex", -1);
    const JValue* sid = channel->get("SID");
    const qlonglong sidValue = sid ? sid->toInt(-1) : -1;
    if (tpIndex < 0 || sidValue < 0) return {};
    return favoriteChannelId(tpIndex, sidValue);
}

QSet<QString> favoriteIdSet(const JObjectPtr& object, const QString& key) {
    QSet<QString> set;
    if (!object) return set;
    const JValue* value = object->get(key);
    if (!value || !value->isArray()) return set;
    for (const JValue& item : value->items()) {
        const QString raw = item.toString().trimmed();
        const QStringList parts = raw.split('-', Qt::KeepEmptyParts);
        if (parts.size() == 2) {
            bool tpOk = false;
            bool sidOk = false;
            const qlonglong tpIndex = parts[0].toLongLong(&tpOk);
            const qlonglong sid = parts[1].toLongLong(&sidOk);
            if (tpOk && sidOk && tpIndex >= 0 && sid >= 0) {
                set.insert(favoriteChannelId(tpIndex, sid));
                continue;
            }
        }

        // Older lists may store the channel's per-type index directly.
        bool indexOk = false;
        const qlonglong index = raw.toLongLong(&indexOk);
        if (indexOk && index >= 0) set.insert(QStringLiteral("index:%1").arg(index));
    }
    return set;
}

bool isFavoriteChannel(const JObjectPtr& channel, const QSet<QString>& ids) {
    if (!channel) return false;
    const QString id = favoriteChannelId(channel);
    if (!id.isEmpty() && ids.contains(id)) return true;
    const qlonglong index = channel->integer("Index", -1);
    return index >= 0 && ids.contains(QStringLiteral("index:%1").arg(index));
}

int favoriteChannelCount(const QVector<JObjectPtr>& channels,
                         const QVector<JObjectPtr>& favorites) {
    QSet<QString> tvIds, radioIds;
    for (const JObjectPtr& favorite : favorites) {
        tvIds.unite(favoriteIdSet(favorite, "TVChs"));
        radioIds.unite(favoriteIdSet(favorite, "RadioChs"));
    }

    int count = 0;
    for (const JObjectPtr& channel : channels) {
        if (!channel) continue;
        if (channel->string("TVType") == TV) {
            if (isFavoriteChannel(channel, tvIds)) ++count;
        } else if (isFavoriteChannel(channel, radioIds)) {
            ++count;
        }
    }
    return count;
}

QString normalizedCategoryIndex(const QString& category, const QString& prefix) {
    return category.mid(prefix.size());
}

class EditCommand : public UndoCommand {
public:
    struct Entry {
        JObjectPtr object;
        QString key;
        JValue oldValue;
        JValue newValue;
    };

    EditCommand(QVector<Entry> entries, QString label)
        : m_entries(std::move(entries)), m_label(std::move(label)) {}

    void undo() override {
        for (const Entry& entry : m_entries) entry.object->set(entry.key, entry.oldValue);
    }
    void redo() override {
        for (const Entry& entry : m_entries) entry.object->set(entry.key, entry.newValue);
    }
    QString text() const override { return m_label; }

private:
    QVector<Entry> m_entries;
    QString m_label;
};

class AddObjectCommand : public UndoCommand {
public:
    AddObjectCommand(std::shared_ptr<ChlDocument> doc, JObjectPtr object, QString label)
        : m_doc(std::move(doc)), m_object(std::move(object)), m_label(std::move(label)) {}

    void undo() override {
        const int position = m_doc->objectIndex(m_object);
        if (position >= 0) m_doc->objects.removeAt(position);
    }
    void redo() override {
        if (m_doc->objectIndex(m_object) < 0) {
            m_position = m_doc->insertionIndex(m_object);
            m_doc->objects.insert(m_position, m_object);
        }
    }
    QString text() const override { return m_label; }

private:
    std::shared_ptr<ChlDocument> m_doc;
    JObjectPtr m_object;
    QString m_label;
    int m_position = -1;
};

class DeleteObjectsCommand : public UndoCommand {
public:
    DeleteObjectsCommand(std::shared_ptr<ChlDocument> doc, QVector<JObjectPtr> objects, QString label)
        : m_doc(std::move(doc)), m_label(std::move(label)) {
        for (const JObjectPtr& object : objects) {
            const int position = m_doc->objectIndex(object);
            if (position >= 0) m_entries.append({position, object});
        }
    }

    void undo() override {
        QVector<QPair<int, JObjectPtr>> sorted = m_entries;
        std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) {
            return a.first < b.first;
        });
        for (const auto& entry : sorted) {
            if (m_doc->objectIndex(entry.second) < 0)
                m_doc->objects.insert(qMin(entry.first, m_doc->objects.size()), entry.second);
        }
    }

    void redo() override {
        for (const auto& entry : m_entries) {
            const int position = m_doc->objectIndex(entry.second);
            if (position >= 0) m_doc->objects.removeAt(position);
        }
    }

    QString text() const override { return m_label; }

private:
    std::shared_ptr<ChlDocument> m_doc;
    QVector<QPair<int, JObjectPtr>> m_entries;
    QString m_label;
};

class MoveObjectCommand : public UndoCommand {
public:
    MoveObjectCommand(std::shared_ptr<ChlDocument> doc, JObjectPtr object, JObjectPtr target, QString label)
        : m_doc(std::move(doc)), m_object(std::move(object)), m_target(std::move(target)),
          m_label(std::move(label)) {
        m_original = m_doc->objectIndex(m_object);
    }

    void redo() override {
        if (!m_object || !m_target) return;
        const int source = m_doc->objectIndex(m_object);
        if (source < 0) return;
        m_doc->objects.removeAt(source);
        const int target = m_doc->objectIndex(m_target);
        if (target >= 0) m_doc->objects.insert(target, m_object);
    }

    void undo() override {
        const int source = m_doc->objectIndex(m_object);
        if (source >= 0) m_doc->objects.removeAt(source);
        m_doc->objects.insert(qMin(m_original, m_doc->objects.size()), m_object);
    }

    QString text() const override { return m_label; }

private:
    std::shared_ptr<ChlDocument> m_doc;
    JObjectPtr m_object;
    JObjectPtr m_target;
    QString m_label;
    int m_original = 0;
};

class NormalizeCommand : public UndoCommand {
public:
    explicit NormalizeCommand(std::shared_ptr<ChlDocument> doc) : m_doc(std::move(doc)) {
        for (const JObjectPtr& channel : m_doc->channels)
            m_old.append({channel, channel->integer("Index", -1)});
    }

    void redo() override { m_doc->normalizeIndexes(); }

    void undo() override {
        for (const auto& entry : m_old) entry.first->set("Index", jv(entry.second));
    }

    QString text() const override { return QStringLiteral("Renumber channels"); }

private:
    std::shared_ptr<ChlDocument> m_doc;
    QVector<QPair<JObjectPtr, qlonglong>> m_old;
};

int compareValues(const QString& left, const QString& right) {
    const bool leftNull = left == QStringLiteral("—");
    const bool rightNull = right == QStringLiteral("—");
    if (leftNull && rightNull) return 0;
    if (leftNull) return 1;
    if (rightNull) return -1;

    bool leftNumeric = false, rightNumeric = false;
    const double leftNumber = left.toDouble(&leftNumeric);
    const double rightNumber = right.toDouble(&rightNumeric);
    if (leftNumeric && rightNumeric) {
        if (leftNumber < rightNumber) return -1;
        if (leftNumber > rightNumber) return 1;
        return 0;
    }
    const int folded = QString::compare(left.toCaseFolded(), right.toCaseFolded(), Qt::CaseSensitive);
    if (folded < 0) return -1;
    if (folded > 0) return 1;
    return 0;
}

} // namespace

QStringList TableColumns::forMode(EditorMode mode) {
    if (mode == EditorMode::Transponders) {
        return {QStringLiteral("#"), QStringLiteral("Satellite"), QStringLiteral("Angle"),
                QStringLiteral("Band"), QStringLiteral("Frequency"), QStringLiteral("Pol"),
                QStringLiteral("SR"), QStringLiteral("FEC"), QStringLiteral("PLS"),
                QStringLiteral("Multistream"), QStringLiteral("T2-MI"),
                QStringLiteral("Channels"), QStringLiteral("Index")};
    }
    if (mode == EditorMode::Favourites) {
        return {QStringLiteral("#"), QStringLiteral("Name"), QStringLiteral("TV channels"),
                QStringLiteral("Radio channels"), QStringLiteral("Index")};
    }
    return {QStringLiteral("#"), QStringLiteral("Picon"), QStringLiteral("Type"),
            QStringLiteral("Name"), QStringLiteral("Satellite"), QStringLiteral("Frequency"), QStringLiteral("Pol"),
            QStringLiteral("SR"), QStringLiteral("SID"), QStringLiteral("Provider"),
            QStringLiteral("Video"), QStringLiteral("CA"), QStringLiteral("Lock"),
            QStringLiteral("Skip"), QStringLiteral("Hide"), QStringLiteral("Index"),
            QStringLiteral("TP"), QStringLiteral("T2-MI")};
}

QSet<int> TableColumns::centered(EditorMode mode) {
    if (mode == EditorMode::Transponders)
        return {0, 3, 5, 6, 7, 8, 11, 12};
    if (mode == EditorMode::Favourites)
        return {0, 2, 3, 4};
    return {0, 1, 2, 4, 5, 6, 7, 8, 11, 12, 13, 14, 15, 16};
}

QString TableColumns::inlineKey(EditorMode mode, int column) {
    if (mode == EditorMode::Channels) {
        if (column == 3) return QStringLiteral("Name");
        if (column == 9) return QStringLiteral("Provider");
    } else if (mode == EditorMode::Transponders) {
        if (column == 4) return QStringLiteral("Freq");
        if (column == 6) return QStringLiteral("SR");
        if (column == 7) return QStringLiteral("FEC");
    } else if (mode == EditorMode::Favourites) {
        if (column == 1) return QStringLiteral("Name");
    }
    return {};
}

void TableData::rebuild(const std::shared_ptr<ChlDocument>& document, EditorMode editorMode) {
    doc = document;
    mode = editorMode;
    channelsByTp.clear();
    tpsBySat.clear();
    channelsBySat.clear();
    t2miByTp.clear();
    if (!doc) return;

    for (const JObjectPtr& channel : doc->channels) {
        const qlonglong tpIndex = channel->integer("TPIndex", -1);
        channelsByTp[tpIndex] += 1;
        const JObjectPtr tp = doc->tpForChannel(channel);
        if (tp) channelsBySat[tp->integer("SatIndex", -1)] += 1;

        T2MiCount& info = t2miByTp[tpIndex];
        if (channel->integer("t2miPg", 0) || channel->integer("t2miPlpId", 0)) {
            if (info.count == 0) {
                info.pg = channel->integer("t2miPg", 0);
                info.plp = channel->integer("t2miPlpId", 0);
                info.pid = channel->integer("t2miPayloadPid", 0);
            }
            info.count += 1;
        }
    }
    for (const JObjectPtr& tp : doc->tps) tpsBySat[tp->integer("SatIndex", -1)] += 1;
}

QString TableData::value(const JObjectPtr& object, int column, int rowIndex) const {
    if (!object) return {};
    if (mode == EditorMode::Channels) {
        if (column == 0) return QString::number(rowIndex + 1);
        if (column == 1) return {};
        if (column == 2) return object->string("TVType");
        if (column == 3) return object->string("Name");
        if (column >= 4 && column <= 7) {
            const JObjectPtr tp = doc ? doc->tpForChannel(object) : JObjectPtr();
            if (!tp) return column == 4 ? QStringLiteral("—") : QString();
            if (column == 4) return doc->satName(tp);
            if (column == 5) return tp->string("Freq", QStringLiteral("—"));
            if (column == 6) return tp->string("Pol");
            return tp->string("SR", QStringLiteral("—"));
        }
        if (column == 8) return object->string("SID");
        if (column == 9) return object->string("Provider");
        if (column == 10) return object->string("VideoType");
        if (column == 11) return QString::number(object->integer("CA", 0));
        if (column == 12) return QString::number(object->integer("Lock", 0));
        if (column == 13) return QString::number(object->integer("Skip", 0));
        if (column == 14) return QString::number(object->integer("Hide", 0));
        if (column == 15) return QString::number(object->integer("Index", 0));
        if (column == 16) return QString::number(object->integer("TPIndex", 0));
        if (column == 17) return channelT2miSummary(object);
        return {};
    }
    if (mode == EditorMode::Transponders) {
        if (column == 0) return QString::number(rowIndex + 1);
        if (column == 1) return doc ? doc->satName(object) : QStringLiteral("—");
        if (column == 2 || column == 3) {
            const JObjectPtr sat = doc ? doc->satByIndex.value(object->integer("SatIndex", -1)) : JObjectPtr();
            if (column == 2) return sat ? formatSatAngle(sat->get("Angle")) : QStringLiteral("—");
            return sat ? sat->string("Band", QStringLiteral("—")) : QStringLiteral("—");
        }
        if (column == 4) return object->string("Freq", QStringLiteral("—"));
        if (column == 5) return object->string("Pol", QStringLiteral("—"));
        if (column == 6) return object->string("SR", QStringLiteral("—"));
        if (column == 7) return object->string("FEC", QStringLiteral("—"));
        if (column == 8) {
            const JValue* pls = object->get("plsNumber");
            return pls ? pls->toDisplayString() : QString();
        }
        if (column == 9) return multistreamSummary(object);
        if (column == 10) {
            const T2MiCount info = t2miByTp.value(object->integer("Index", -1));
            return t2miSummary(T2MiInfo{info.count, {}, {}, info.pg, info.plp, info.pid});
        }
        if (column == 11) return QString::number(channelsByTp.value(object->integer("Index", -1)));
        if (column == 12) return QString::number(object->integer("Index", 0));
        return {};
    }
    if (column == 0) return QString::number(rowIndex + 1);
    if (column == 1) return object->string("Name");
    if (column == 2) return QString::number(arraySize(object, "TVChs"));
    if (column == 3) return QString::number(arraySize(object, "RadioChs"));
    if (column == 4) return QString::number(object->integer("Index", 0));
    return {};
}

QString TableData::searchText(const JObjectPtr& object, int rowIndex) const {
    const QStringList columns = TableColumns::forMode(mode);
    QStringList parts;
    parts.reserve(columns.size());
    for (int column = 0; column < columns.size(); ++column) parts.append(value(object, column, rowIndex));
    return parts.join(QChar(0x1f)).toCaseFolded();
}

ChlTableModel::ChlTableModel(QObject* parent) : QAbstractTableModel(parent) {}

void ChlTableModel::prepare(const std::shared_ptr<ChlDocument>& doc, EditorMode mode) {
    m_mode = mode;
    table.rebuild(doc, mode);
}

void ChlTableModel::setRows(const QVector<JObjectPtr>& rows) {
    beginResetModel();
    m_rows = rows;
    endResetModel();
}

JObjectPtr ChlTableModel::objectAt(int row) const {
    return row >= 0 && row < m_rows.size() ? m_rows[row] : JObjectPtr();
}

int ChlTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : m_rows.size();
}

int ChlTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : TableColumns::forMode(m_mode).size();
}

QVariant ChlTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid()) return {};
    const JObjectPtr object = objectAt(index.row());
    if (!object) return {};
    const int column = index.column();
    if (role == Qt::TextAlignmentRole) {
        int alignment = Qt::AlignVCenter | Qt::AlignLeft;
        if (TableColumns::centered(m_mode).contains(column)) alignment = Qt::AlignCenter;
        return alignment;
    }
    if (role == Qt::FontRole) {
        if (m_mode == EditorMode::Channels && column == 3) {
            QFont font = QGuiApplication::font();
            font.setBold(true);
            return font;
        }
        return {};
    }
    if (role == Qt::DisplayRole || role == Qt::EditRole || role == Qt::ToolTipRole) {
        return table.value(object, column, index.row());
    }
    if (role == Qt::ForegroundRole) {
        const QString value = table.value(object, column, index.row());
        const Palette& palette = themePalette(dark);
        if (m_mode == EditorMode::Channels && column >= 12 && column <= 14 && value == "1")
            return QColor(palette.warning);
        if (m_mode == EditorMode::Transponders && (column == 9 || column == 10) && value != "—")
            return QColor(palette.accent);
        if (m_mode == EditorMode::Channels && column == 17 && value != "—")
            return QColor(palette.accent);
        if (value == "—") return QColor(palette.muted);
        return {};
    }
    return {};
}

QVariant ChlTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole) return {};
    if (orientation == Qt::Horizontal) {
        const QStringList columns = TableColumns::forMode(m_mode);
        return section >= 0 && section < columns.size() ? columns[section] : QVariant();
    }
    return section + 1;
}

Qt::ItemFlags ChlTableModel::flags(const QModelIndex& index) const {
    Qt::ItemFlags result = QAbstractTableModel::flags(index);
    if (index.isValid() && !TableColumns::inlineKey(m_mode, index.column()).isEmpty())
        result |= Qt::ItemIsEditable;
    return result;
}

bool ChlTableModel::setData(const QModelIndex& index, const QVariant& value, int role) {
    if (!index.isValid() || role != Qt::EditRole) return false;
    const QString key = TableColumns::inlineKey(m_mode, index.column());
    const JObjectPtr object = objectAt(index.row());
    if (key.isEmpty() || !object) return false;
    const QString text = value.toString();
    const JValue* old = object->get(key);
    if (old && old->toString() == text) return false;
    if (inlineEdit && inlineEdit(object, key, text)) {
        emit dataChanged(index, index);
        return true;
    }
    return false;
}

void UndoStack::push(const std::shared_ptr<UndoCommand>& command) {
    if (!command) return;
    if (m_cleanIndex > m_index) m_cleanIndex = -1;
    m_commands.resize(m_index);
    m_commands.append(command);
    command->redo();
    ++m_index;
}

bool UndoStack::undo() {
    if (m_index <= 0) return false;
    --m_index;
    m_commands[m_index]->undo();
    return true;
}

bool UndoStack::redo() {
    if (m_index >= m_commands.size()) return false;
    m_commands[m_index]->redo();
    ++m_index;
    return true;
}

void UndoStack::clear() {
    m_commands.clear();
    m_index = 0;
    m_cleanIndex = 0;
}

QString UndoStack::undoText() const {
    return m_index > 0 ? m_commands[m_index - 1]->text() : QString();
}

QString UndoStack::redoText() const {
    return m_index < m_commands.size() ? m_commands[m_index]->text() : QString();
}

DocumentController::DocumentController(const std::shared_ptr<ChlDocument>& doc,
                                       EditorMode mode,
                                       std::shared_ptr<ChlTableModel> model,
                                       std::shared_ptr<UndoStack> undo)
    : m_doc(doc), m_editorMode(mode), m_model(std::move(model)), m_undo(std::move(undo)) {
    category = mode == EditorMode::Transponders ? QStringLiteral("tps")
               : mode == EditorMode::Favourites ? QStringLiteral("favall")
                                                : QStringLiteral("all");
    m_model->inlineEdit = [this](const JObjectPtr& object, const QString& key, const QString& value) {
        editObject(object, {{key, jv(value)}}, QStringLiteral("Edit %1").arg(key));
        return true;
    };
    rebuildRows();
}

void DocumentController::setCategory(const QString& newCategory) {
    if (category == newCategory) return;
    category = newCategory;
    sortColumn = -1;
    sortOrder = Qt::AscendingOrder;
    rebuildRows();
    notifyChanged();
}

void DocumentController::sortBy(int column, Qt::SortOrder order) {
    sortColumn = column;
    sortOrder = order;
    rebuildRows();
    notifyChanged();
}

void DocumentController::resetSort() {
    sortColumn = -1;
    sortOrder = Qt::AscendingOrder;
}

void DocumentController::setSearch(const QString& text) {
    if (searchText == text) return;
    searchText = text;
    rebuildRows();
    notifyChanged();
}

void DocumentController::setFlagFilter(const QString& flag) {
    if (flagFilter == flag) return;
    flagFilter = flag;
    rebuildRows();
    notifyChanged();
}

void DocumentController::rebuildRows() {
    QVector<JObjectPtr> all = objectsForCategory();
    EditorMode tableMode = m_editorMode == EditorMode::Transponders
                               ? EditorMode::Transponders
                               : (m_editorMode == EditorMode::Favourites && category == "favs"
                                      ? EditorMode::Favourites
                                      : EditorMode::Channels);
    m_model->prepare(m_doc, tableMode);

    QVector<QPair<JObjectPtr, int>> filtered;
    filtered.reserve(all.size());
    const QString needle = searchText.toCaseFolded();
    for (int i = 0; i < all.size(); ++i) {
        const JObjectPtr& object = all[i];
        if (!object) continue;
        if (!needle.isEmpty() && !m_model->table.searchText(object, i).contains(needle)) continue;
        if (tableMode == EditorMode::Channels && !flagFilter.isEmpty()) {
            if (flagFilter == "Visible") {
                if (object->integer("Hide", 0) != 0) continue;
            } else if (object->integer(flagFilter, 0) != 1) {
                continue;
            }
        }
        filtered.append({object, i});
    }

    if (sortColumn >= 0) {
        std::stable_sort(filtered.begin(), filtered.end(), [&](const auto& left, const auto& right) {
            const int comparison = compareValues(
                m_model->table.value(left.first, sortColumn, left.second),
                m_model->table.value(right.first, sortColumn, right.second));
            return sortOrder == Qt::AscendingOrder ? comparison < 0 : comparison > 0;
        });
    }

    QVector<JObjectPtr> rows;
    rows.reserve(filtered.size());
    for (const auto& entry : filtered) rows.append(entry.first);
    m_model->setRows(rows);
}

void DocumentController::rebuildFromDocument() { rebuildRows(); }

QVector<JObjectPtr> DocumentController::objectsForCategory() const {
    const QString cat = category;
    if (cat == "all") return m_doc->channels;
    if (cat == "tv") {
        QVector<JObjectPtr> rows;
        for (const JObjectPtr& channel : m_doc->channels)
            if (channel->string("TVType") == TV) rows.append(channel);
        return rows;
    }
    if (cat == "radio") {
        QVector<JObjectPtr> rows;
        for (const JObjectPtr& channel : m_doc->channels)
            if (channel->string("TVType") != TV) rows.append(channel);
        return rows;
    }
    if (cat == "favs") return m_doc->favs;
    if (cat == "sats") return m_doc->sats;
    if (cat == "tps") return m_doc->tps;
    if (cat.startsWith("chsat:") || cat.startsWith("sat:")) {
        const qlonglong satIndex = normalizedCategoryIndex(cat, cat.startsWith("chsat:") ? "chsat:" : "sat:").toLongLong();
        QSet<qlonglong> tpIndexes;
        for (const JObjectPtr& tp : m_doc->tps)
            if (tp->integer("SatIndex", -1) == satIndex) tpIndexes.insert(tp->integer("Index", -1));
        QVector<JObjectPtr> rows;
        for (const JObjectPtr& channel : m_doc->channels)
            if (tpIndexes.contains(channel->integer("TPIndex", -1))) rows.append(channel);
        return rows;
    }
    if (cat.startsWith("tpsat:")) {
        const qlonglong satIndex = cat.mid(6).toLongLong();
        QVector<JObjectPtr> rows;
        for (const JObjectPtr& tp : m_doc->tps)
            if (tp->integer("SatIndex", -1) == satIndex) rows.append(tp);
        return rows;
    }
    if (cat.startsWith("tp:")) {
        const qlonglong tpIndex = cat.mid(3).toLongLong();
        QVector<JObjectPtr> rows;
        for (const JObjectPtr& channel : m_doc->channels)
            if (channel->integer("TPIndex", -1) == tpIndex) rows.append(channel);
        return rows;
    }
    if (cat == "favall" || cat.startsWith("fav:")) {
        QSet<QString> tvIds, radioIds;
        if (cat == "favall") {
            for (const JObjectPtr& fav : m_doc->favs) {
                tvIds.unite(favoriteIdSet(fav, "TVChs"));
                radioIds.unite(favoriteIdSet(fav, "RadioChs"));
            }
        } else {
            const qlonglong favIndex = cat.mid(4).toLongLong();
            for (const JObjectPtr& fav : m_doc->favs) {
                if (fav->integer("Index", -1) == favIndex) {
                    tvIds = favoriteIdSet(fav, "TVChs");
                    radioIds = favoriteIdSet(fav, "RadioChs");
                    break;
                }
            }
        }
        QVector<JObjectPtr> rows;
        for (const JObjectPtr& channel : m_doc->channels) {
            if (channel->string("TVType") == TV) {
                if (isFavoriteChannel(channel, tvIds)) rows.append(channel);
            } else if (isFavoriteChannel(channel, radioIds)) {
                rows.append(channel);
            }
        }
        return rows;
    }
    return m_doc->channels;
}

QHash<QString, int> DocumentController::categoryCounts() const {
    QHash<QString, int> counts;
    if (m_editorMode == EditorMode::Transponders) {
        counts["tps"] = m_doc->tps.size();
        for (const JObjectPtr& sat : m_doc->sats) {
            int count = 0;
            const qlonglong satIndex = sat->integer("Index", -1);
            for (const JObjectPtr& tp : m_doc->tps)
                if (tp->integer("SatIndex", -1) == satIndex) ++count;
            counts[QStringLiteral("tpsat:%1").arg(satIndex)] = count;
        }
        return counts;
    }
    if (m_editorMode == EditorMode::Favourites) {
        for (const JObjectPtr& fav : m_doc->favs) {
            counts[QStringLiteral("fav:%1").arg(fav->integer("Index", -1))] =
                favoriteChannelCount(m_doc->channels, QVector<JObjectPtr>{fav});
        }
        counts["favall"] = favoriteChannelCount(m_doc->channels, m_doc->favs);
        return counts;
    }
    counts["all"] = m_doc->channels.size();
    int tv = 0, radio = 0;
    QHash<qlonglong, int> channelsBySat;
    QHash<qlonglong, qlonglong> tpSat;
    for (const JObjectPtr& tp : m_doc->tps) tpSat.insert(tp->integer("Index", -1), tp->integer("SatIndex", -1));
    for (const JObjectPtr& channel : m_doc->channels) {
        if (channel->string("TVType") == TV) ++tv;
        else ++radio;
        const qlonglong tpIndex = channel->integer("TPIndex", -1);
        channelsBySat[tpSat.value(tpIndex, -1)] += 1;
    }
    counts["tv"] = tv;
    counts["radio"] = radio;
    counts["favall"] = favoriteChannelCount(m_doc->channels, m_doc->favs);
    for (const JObjectPtr& sat : m_doc->sats) {
        const qlonglong satIndex = sat->integer("Index", -1);
        counts[QStringLiteral("chsat:%1").arg(satIndex)] = channelsBySat.value(satIndex);
    }
    return counts;
}

QString DocumentController::categoryLabel(const QString& cat) const {
    if (cat == "all") return QStringLiteral("All channels");
    if (cat == "tv") return QStringLiteral("TV channels");
    if (cat == "radio") return QStringLiteral("Radio channels");
    if (cat == "tps") return QStringLiteral("All transponders");
    if (cat == "favall") return QStringLiteral("All favourite channels");
    if (cat.startsWith("chsat:") || cat.startsWith("sat:")) {
        const qlonglong index = cat.mid(cat.indexOf(':') + 1).toLongLong();
        const JObjectPtr sat = m_doc->satByIndex.value(index);
        return sat ? sat->string("Name") : cat;
    }
    if (cat.startsWith("tpsat:")) {
        const qlonglong index = cat.mid(6).toLongLong();
        const JObjectPtr sat = m_doc->satByIndex.value(index);
        return sat ? QStringLiteral("%1 (%2)").arg(sat->string("Name"), formatSatAngle(sat->get("Angle"))) : cat;
    }
    if (cat.startsWith("fav:")) {
        const qlonglong index = cat.mid(4).toLongLong();
        for (const JObjectPtr& fav : m_doc->favs)
            if (fav->integer("Index", -1) == index) return fav->string("Name");
    }
    return cat;
}

void DocumentController::editObject(const JObjectPtr& object,
                                    const QVector<QPair<QString, JValue>>& updates,
                                    const QString& text) {
    if (!object) return;
    QVector<EditCommand::Entry> entries;
    for (const auto& update : updates) {
        const JValue* old = object->get(update.first);
        const JValue oldValue = old ? old->clone() : JValue::nullValue();
        if (old && old->equals(update.second)) continue;
        if (!old && update.second.isNull()) continue;
        entries.append({object, update.first, oldValue, update.second.clone()});
    }
    if (entries.isEmpty()) return;
    m_undo->push(std::make_shared<EditCommand>(entries, text));
    m_doc->reindex();
    m_pendingSelection = object;
    rebuildRows();
    notifyChanged();
}

void DocumentController::editObjects(
    const QVector<QPair<JObjectPtr, QVector<QPair<QString, JValue>>>>& edits,
    const QString& text) {
    QVector<EditCommand::Entry> entries;
    for (const auto& edit : edits) {
        for (const auto& update : edit.second) {
            const JValue* old = edit.first->get(update.first);
            const JValue oldValue = old ? old->clone() : JValue::nullValue();
            if (old && old->equals(update.second)) continue;
            if (!old && update.second.isNull()) continue;
            entries.append({edit.first, update.first, oldValue, update.second.clone()});
        }
    }
    if (entries.isEmpty()) return;
    m_undo->push(std::make_shared<EditCommand>(entries, text));
    m_doc->reindex();
    rebuildRows();
    notifyChanged();
}

void DocumentController::addObject(const JObjectPtr& object, const QString& text) {
    if (!object) return;
    m_undo->push(std::make_shared<AddObjectCommand>(m_doc, object, text));
    m_doc->reindex();
    m_pendingSelection = object;
    rebuildRows();
    notifyChanged();
}

void DocumentController::deleteObjects(const QVector<JObjectPtr>& objects, const QString& text) {
    QVector<JObjectPtr> valid;
    for (const JObjectPtr& object : objects) {
        if (object && object->type() != "index" && m_doc->objectIndex(object) >= 0)
            valid.append(object);
    }
    if (valid.isEmpty()) return;
    m_undo->push(std::make_shared<DeleteObjectsCommand>(m_doc, valid, text));
    m_doc->reindex();
    rebuildRows();
    notifyChanged();
}

void DocumentController::moveObject(const JObjectPtr& object, const JObjectPtr& target, const QString& text) {
    if (!object || object.get() == target.get()) return;
    m_undo->push(std::make_shared<MoveObjectCommand>(m_doc, object, target, text));
    m_doc->reindex();
    m_pendingSelection = object;
    rebuildRows();
    notifyChanged();
}

void DocumentController::normalize() {
    m_undo->push(std::make_shared<NormalizeCommand>(m_doc));
    m_doc->reindex();
    rebuildRows();
    notifyChanged();
}

void DocumentController::setFlags(const QVector<JObjectPtr>& objects, const QString& key, int value) {
    QVector<QPair<JObjectPtr, QVector<QPair<QString, JValue>>>> edits;
    for (const JObjectPtr& object : objects)
        if (object && object->integer(key, 0) != value)
            edits.append({object, {{key, jv(value)}}});
    editObjects(edits, QStringLiteral("Set %1").arg(key));
}

JObjectPtr DocumentController::duplicateChannel(const JObjectPtr& object) {
    if (!object || object->type() != "ch") return {};
    auto clone = std::make_shared<JObject>();
    for (const auto& pair : object->fields) clone->fields.append({pair.first, pair.second.clone()});
    const QString kind = object->string("TVType", TV);
    clone->set("Index", jv(m_doc->nextIndex(kind)));
    clone->set("Name", jv(object->string("Name") + QStringLiteral(" copy")));
    addObject(clone, QStringLiteral("Duplicate channel"));
    return clone;
}

void DocumentController::undo() {
    if (!m_undo->undo()) return;
    m_doc->reindex();
    rebuildRows();
    notifyChanged();
}

void DocumentController::redo() {
    if (!m_undo->redo()) return;
    m_doc->reindex();
    rebuildRows();
    notifyChanged();
}

void DocumentController::markSaved() { m_undo->setClean(); }

bool DocumentController::save(const QString& target, QString* error) {
    const bool ok = m_doc->save(target, error);
    if (ok) {
        m_undo->setClean();
        notifyChanged();
    }
    return ok;
}

JObjectPtr DocumentController::takePendingSelection() {
    JObjectPtr object = m_pendingSelection;
    m_pendingSelection.reset();
    return object;
}

void DocumentController::notifyChanged() {
    if (changed) changed();
}
