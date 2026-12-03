#include "qmlcontroller.h"

#include <QFileInfo>
#include <QTextStream>
#include <QDir>
#include <QRegularExpression>
#include <QProcess>
#include <algorithm>

QmlController::QmlController(QObject* parent) : QObject(parent) {
    newFile();
}

QmlController::DocState* QmlController::current() {
    if (m_activeTab < 0 || m_activeTab >= m_tabs.size()) return nullptr;
    return &m_tabs[m_activeTab];
}

const QmlController::DocState* QmlController::current() const {
    if (m_activeTab < 0 || m_activeTab >= m_tabs.size()) return nullptr;
    return &m_tabs[m_activeTab];
}

ChlTableModel* QmlController::model() const {
    auto* c = const_cast<QmlController*>(this)->current();
    return c ? c->model.get() : nullptr;
}

QString QmlController::filePath() const { auto* c = current(); return c && c->doc ? c->doc->path : QString(); }

QString QmlController::fileName() const {
    auto* c = current();
    if (!c || !c->doc) return QStringLiteral("Untitled.chl");
    return c->doc->path.isEmpty() ? QStringLiteral("Untitled.chl") : QFileInfo(c->doc->path).fileName();
}

int QmlController::mode() const { auto* c = current(); return c ? static_cast<int>(c->mode) : 0; }
QString QmlController::category() const { auto* c = current(); return c ? c->category : QStringLiteral("all"); }
int QmlController::totalCount() const {
    auto* c = current();
    if (!c || !c->doc) return 0;
    if (c->mode == EditorMode::Transponders) return c->doc->tps.size();
    if (c->mode == EditorMode::Favourites) return c->doc->favs.size();
    return c->doc->channels.size();
}
int QmlController::visibleCount() const { auto* c = current(); return c && c->model ? c->model->visibleCount() : 0; }
// statusText defined inline in header
// hasSelection defined inline in header

void QmlController::connectCurrent() {
    auto* c = current();
    if (!c || !c->controller) return;
    c->controller->changed = [this] {
        rebuild();
        emit undoChanged();
        emit tabsChanged();
    };
}

bool QmlController::openFile(const QString& path) {
    QString err;
    auto doc = ChlDocument::load(path, &err);
    if (!doc) { emit errorOccurred(err.isEmpty() ? QStringLiteral("Failed to open file") : err); return false; }
    DocState state;
    state.doc = doc;
    state.model = std::make_shared<ChlTableModel>();
    state.undo = std::make_shared<UndoStack>();
    state.mode = EditorMode::Channels;
    state.category = QStringLiteral("all");
    state.model->prepare(state.doc, state.mode);
    state.controller = std::make_shared<DocumentController>(state.doc, state.mode, state.model, state.undo);
    m_tabs.append(std::move(state));
    m_activeTab = m_tabs.size() - 1;
    connectCurrent();
    rebuild();
    emit filePathChanged();
    emit modeChanged();
    emit categoryChanged();
    emit searchTextChanged();
    emit sortChanged();
    emit selectionChanged();
    emit countsChanged();
    emit statusChanged();
    return true;
}

bool QmlController::saveFile(const QString& path) {
    auto* c = current();
    if (!c || !c->controller) return false;
    QString target = path.isEmpty() ? filePath() : path;
    if (target.isEmpty()) return false;
    QString err;
    if (!c->controller->save(target, &err)) { emit errorOccurred(err.isEmpty() ? QStringLiteral("Failed to save file") : err); return false; }
    emit filePathChanged();
    emit undoChanged();
    emit tabsChanged();
    updateStatus();
    emit statusChanged();
    return true;
}

void QmlController::newFile() {
    DocState state;
    state.doc = ChlDocument::empty();
    state.model = std::make_shared<ChlTableModel>();
    state.undo = std::make_shared<UndoStack>();
    state.mode = EditorMode::Channels;
    state.category = QStringLiteral("all");
    state.model->prepare(state.doc, state.mode);
    state.controller = std::make_shared<DocumentController>(state.doc, state.mode, state.model, state.undo);
    m_tabs.append(std::move(state));
    m_activeTab = m_tabs.size() - 1;
    connectCurrent();
    rebuild();
}

void QmlController::closeTab(int index) {
    if (index < 0) index = m_activeTab;
    if (index < 0 || index >= m_tabs.size()) return;
    if (m_tabs.size() == 1) {
        newFile();
        m_tabs.removeAt(0);
        m_activeTab = 0;
        emit tabsChanged();
        connectCurrent();
        rebuild();
        return;
    }
    m_tabs.removeAt(index);
    if (m_activeTab >= index) m_activeTab = std::max(0, m_activeTab - 1);
    if (m_activeTab >= m_tabs.size()) m_activeTab = m_tabs.size() - 1;
    emit tabsChanged();
    connectCurrent();
    rebuild();
}

void QmlController::setActiveTab(int index) {
    if (index < 0 || index >= m_tabs.size() || index == m_activeTab) return;
    m_activeTab = index;
    connectCurrent();
    rebuild();
}

void QmlController::setMode(int mode) {
    auto* c = current();
    if (!c) return;
    EditorMode next = static_cast<EditorMode>(qBound(0, mode, 2));
    if (next == c->mode) return;
    c->mode = next;
    QString newCat = next == EditorMode::Transponders ? QStringLiteral("tps")
                     : next == EditorMode::Favourites ? QStringLiteral("favall")
                                                      : QStringLiteral("all");
    c->category = newCat;
    c->searchText.clear();
    c->sortColumn = -1;
    c->sortOrder = Qt::AscendingOrder;
    c->selectedRows.clear();
    c->model->prepare(c->doc, c->mode);
    c->controller = std::make_shared<DocumentController>(c->doc, c->mode, c->model, c->undo);
    c->controller->setCategory(newCat);
    connectCurrent();
    rebuild();
    emit modeChanged();
    emit categoryChanged();
    emit searchTextChanged();
    emit sortChanged();
    emit selectionChanged();
    emit countsChanged();
    emit modelChanged();
}

void QmlController::setCategory(const QString& category) {
    auto* c = current();
    if (!c || category == c->category) return;
    c->category = category;
    if (c->controller) c->controller->setCategory(category);
    rebuild();
    emit categoryChanged();
    emit countsChanged();
}

void QmlController::setSearchText(const QString& text) {
    auto* c = current();
    if (!c || text == c->searchText) return;
    c->searchText = text;
    if (c->controller) c->controller->setSearch(text);
    rebuild();
    emit searchTextChanged();
    emit countsChanged();
}

void QmlController::setDark(bool dark) {
    if (dark == m_dark) return;
    m_dark = dark;
    for (auto& t : m_tabs) if (t.model) t.model->dark = dark;
    emit darkChanged();
}

void QmlController::setUiScale(double scale) {
    const double clamped = qBound(0.25, scale, 3.0);
    if (qFuzzyCompare(clamped + 1.0, m_scale + 1.0)) return;
    m_scale = clamped;
    emit uiScaleChanged();
}

void QmlController::sortByColumn(int column) {
    auto* c = current();
    if (!c || !c->controller) return;
    if (c->sortColumn == column)
        c->sortOrder = c->sortOrder == Qt::AscendingOrder ? Qt::DescendingOrder : Qt::AscendingOrder;
    else { c->sortColumn = column; c->sortOrder = Qt::AscendingOrder; }
    c->controller->sortBy(c->sortColumn, c->sortOrder);
    m_sortColumn = c->sortColumn;
    m_sortOrder = c->sortOrder;
    rebuild();
    emit sortChanged();
}

void QmlController::selectRows(const QVariantList& rows) {
    auto* c = current();
    if (!c) return;
    QVector<int> next;
    for (const QVariant& v : rows) next.append(v.toInt());
    std::sort(next.begin(), next.end());
    if (next == c->selectedRows) return;
    c->selectedRows = next;
    m_selectedRows = next;
    emit selectionChanged();
    updateStatus();
    emit statusChanged();
}

void QmlController::deleteSelection() {
    auto* c = current();
    if (!c || !c->controller || c->selectedRows.isEmpty()) return;
    QVector<JObjectPtr> objects;
    for (int row : c->selectedRows) { auto obj = c->model->objectAt(row); if (obj) objects.append(obj); }
    if (objects.isEmpty()) return;
    c->controller->deleteObjects(objects);
    c->selectedRows.clear();
    m_selectedRows.clear();
    emit selectionChanged();
}

void QmlController::duplicateSelection() {
    auto* c = current();
    if (!c || !c->controller || c->selectedRows.isEmpty()) return;
    for (int row : c->selectedRows) {
        auto obj = c->model->objectAt(row);
        if (obj && obj->type() == "ch") c->controller->addObject(c->doc->newChannel(), QStringLiteral("Add channel"));
    }
}

void QmlController::undo() { auto* c = current(); if (c && c->controller) { c->controller->undo(); emit undoChanged(); } }
void QmlController::redo() { auto* c = current(); if (c && c->controller) { c->controller->redo(); emit undoChanged(); } }
void QmlController::renumber() { auto* c = current(); if (c && c->controller) c->controller->normalize(); }

void QmlController::rebuild() {
    auto* c = current();
    if (c) {
        m_category = c->category;
        m_searchText = c->searchText;
        m_sortColumn = c->sortColumn;
        m_sortOrder = c->sortOrder;
        m_selectedRows = c->selectedRows;
    }
    updateStatus();
    emit countsChanged();
    emit statusChanged();
    emit modelChanged();
}

void QmlController::updateStatus() {
    auto* c = current();
    if (!c || !c->doc) { m_statusText = QStringLiteral("Ready"); return; }
    const int sel = c->selectedRows.size();
    m_statusText = sel > 0 ? QStringLiteral("%1 selected").arg(sel) : QStringLiteral("Ready");
}

QVariantList QmlController::categories() {
    QVariantList out;
    auto* c = current();
    if (!c || !c->doc) return out;

    QVariantMap m;
    if (c->mode == EditorMode::Transponders) {
        m["key"] = QStringLiteral("tps");
        m["label"] = QStringLiteral("All transponders");
        m["count"] = QVariant::fromValue(c->doc->tps.size());
        out.append(m);
    } else if (c->mode == EditorMode::Favourites) {
        m["key"] = QStringLiteral("favall");
        m["label"] = QStringLiteral("All favourite channels");
        m["count"] = QVariant::fromValue(c->doc->favs.size());
        out.append(m);
    } else {
        m["key"] = QStringLiteral("all");
        m["label"] = QStringLiteral("All channels");
        m["count"] = QVariant::fromValue(c->doc->channels.size());
        out.append(m);
    }

    if (c->mode == EditorMode::Channels) {
        // TV channels - count actual TV
        int tv = 0, radio = 0;
        for (const auto& ch : c->doc->channels) {
            if (ch->string("TVType") == QStringLiteral("TV")) tv++;
            else if (ch->string("TVType") == QStringLiteral("Radio")) radio++;
        }
        // TV
        m.clear();
        m["key"] = QStringLiteral("tv");
        m["label"] = QStringLiteral("TV channels");
        m["count"] = QVariant::fromValue(tv);
        out.append(m);
        // Radio
        m.clear();
        m["key"] = QStringLiteral("radio");
        m["label"] = QStringLiteral("Radio channels");
        m["count"] = QVariant::fromValue(radio);
        out.append(m);
        // Favourites
        m.clear();
        m["key"] = QStringLiteral("favall");
        m["label"] = QStringLiteral("Favourite channels");
        m["count"] = QVariant::fromValue(0);
        out.append(m);
        // Satellites - count channels per satellite using correct field name "Index"
        QHash<int, int> chPerSat;
        for (const auto& ch : c->doc->channels) {
            auto tp = c->doc->tpForChannel(ch);
            if (tp) chPerSat[tp->integer("SatIndex", -1)] += 1;
        }
        for (const auto& sat : c->doc->sats) {
            int idx = sat->integer("Index");  // CHL format uses capital "Index"
            m.clear();
            m["key"] = QStringLiteral("sat:%1").arg(idx);
            m["label"] = sat->string("Name");
            m["count"] = QVariant::fromValue(chPerSat.value(idx, 0));
            out.append(m);
        }
    } else if (c->mode == EditorMode::Transponders) {
        // Per-satellite transponder counts; list EVERY satellite in file order,
        // preserving exact satellite names and including satellites with 0 TPs.
        QHash<qlonglong, int> tpCounts;
        for (const auto& tp : c->doc->tps) {
            tpCounts[tp->integer("SatIndex", -1)] += 1;
        }
        for (const auto& sat : c->doc->sats) {
            qlonglong satIdx = sat->integer("Index", -1);
            QString satName = sat->string("Name");
            if (satName.isEmpty()) satName = QStringLiteral("Sat %1").arg(satIdx);
            m.clear();
            m["key"] = QStringLiteral("tpsat:%1").arg(satIdx);
            m["label"] = satName;
            m["count"] = QVariant::fromValue(tpCounts.value(satIdx, 0));
            out.append(m);
        }
    } else {
        // Favourites mode
        m.clear();
        m["key"] = QStringLiteral("favall");
        m["label"] = QStringLiteral("All favourites");
        m["count"] = QVariant::fromValue(c->doc->favs.size());
        out.append(m);
        // Individual favourites
        for (const auto& fav : c->doc->favs) {
            int idx = fav->integer("Index");
            m.clear();
            m["key"] = QStringLiteral("fav:%1").arg(idx);
            m["label"] = fav->string("Name");
            m["count"] = QVariant::fromValue(1);
            out.append(m);
        }
    }

    return out;
}

void QmlController::selectAll() {
    auto* c = current();
    if (!c || !c->model) return;
    QVector<int> rows;
    rows.reserve(c->model->rowCount());
    for (int i = 0; i < c->model->rowCount(); ++i) rows.append(i);
    c->selectedRows = rows;
    m_selectedRows = rows;
    emit selectionChanged();
    updateStatus();
    emit statusChanged();
}

bool QmlController::canUndo() const {
    auto* c = current();
    return c && c->controller && c->controller->canUndo();
}

bool QmlController::canRedo() const {
    auto* c = current();
    return c && c->controller && c->controller->canRedo();
}

QVariantList QmlController::columnLabels() {
    QVariantList out;
    auto* c = current();
    if (!c || !c->model) return out;
    int cols = c->model->columnCount();
    for (int i = 0; i < cols; ++i)
        out.append(c->model->headerData(i, Qt::Horizontal, Qt::DisplayRole).toString());
    return out;
}

QString QmlController::cellText(int row, int column) {
    auto* c = current();
    if (!c || !c->model) return QString();
    return c->model->data(c->model->index(row, column), Qt::DisplayRole).toString();
}

QVariantMap QmlController::rowDetails(int row) {
    QVariantMap out;
    auto* c = current();
    if (!c || !c->model) return out;
    auto obj = c->model->objectAt(row);
    if (!obj) return out;
    out["type"] = obj->type();
    for (const auto& f : obj->fields) {
        if (f.second.isString()) out[f.first] = f.second.toString();
        else if (f.second.isNumber()) out[f.first] = f.second.toInt();
        else if (f.second.isBool()) out[f.first] = f.second.toBool();
    }
    return out;
}

QVariantMap QmlController::objectForEdit(int row) {
    return rowDetails(row);
}

QVariantList QmlController::tabs() {
    QVariantList out;
    for (int i = 0; i < m_tabs.size(); ++i) {
        QVariantMap m;
        m["index"] = i;
        m["name"] = m_tabs[i].doc->path.isEmpty() ? QStringLiteral("Untitled.chl") : QFileInfo(m_tabs[i].doc->path).fileName();
        m["active"] = i == m_activeTab;
        out.append(m);
    }
    return out;
}

bool QmlController::isRowSelected(int row) {
    auto* c = current();
    return c && c->selectedRows.contains(row);
}

QVariantList QmlController::satellites() {
    QVariantList out;
    auto* c = current();
    if (!c || !c->doc) return out;
    for (const auto& sat : c->doc->sats) {
        QVariantMap m;
        m["index"] = sat->integer("Index");
        m["name"] = sat->string("Name");
        out.append(m);
    }
    return out;
}

QVariantList QmlController::allTransponders() {
    QVariantList out;
    auto* c = current();
    if (!c || !c->doc) return out;
    for (const auto& tp : c->doc->tps) {
        QVariantMap m;
        m["index"] = tp->integer("Index");
        m["label"] = QStringLiteral("#%1").arg(tp->integer("Index"));
        out.append(m);
    }
    return out;
}

void QmlController::addChannel() { auto* c = current(); if (c && c->controller && c->doc) c->controller->addObject(c->doc->newChannel()); }
void QmlController::addSatellite() { auto* c = current(); if (c && c->controller && c->doc) c->controller->addObject(c->doc->newSatellite()); }
void QmlController::addTransponder() { auto* c = current(); if (c && c->controller && c->doc) c->controller->addObject(c->doc->newTransponder()); }
void QmlController::addFavorite() { auto* c = current(); if (c && c->controller && c->doc) c->controller->addObject(c->doc->newFavorite()); }

bool QmlController::applyObjectEdit(int row, const QVariantMap& fields) {
    auto* c = current();
    if (!c || !c->controller || !c->model) return false;
    auto obj = c->model->objectAt(row);
    if (!obj) return false;
    QVector<QPair<QString, JValue>> updates;
    for (auto it = fields.begin(); it != fields.end(); ++it) {
        if (it.value().typeId() == QMetaType::Int || it.value().typeId() == QMetaType::LongLong)
            updates.append({it.key(), JValue::number(it.value().toLongLong())});
        else if (it.value().typeId() == QMetaType::Bool)
            updates.append({it.key(), JValue::boolValue(it.value().toBool())});
        else
            updates.append({it.key(), JValue::string(it.value().toString())});
    }
    if (!updates.isEmpty()) c->controller->editObject(obj, updates);
    return true;
}

void QmlController::setFlag(const QString& key, int value) {
    auto* c = current();
    if (!c || !c->controller || c->selectedRows.isEmpty()) return;
    QVector<JObjectPtr> objects;
    for (int row : c->selectedRows) { auto obj = c->model->objectAt(row); if (obj) objects.append(obj); }
    if (!objects.isEmpty()) c->controller->setFlags(objects, key, value);
}

void QmlController::moveSelection(int delta) {
    auto* c = current();
    if (!c || !c->controller || c->selectedRows.size() != 1) return;
    int row = c->selectedRows.first();
    int target = row + delta;
    if (target < 0 || target >= c->model->rowCount()) return;
    auto obj = c->model->objectAt(row);
    auto tgt = c->model->objectAt(target);
    if (obj && tgt) c->controller->moveObject(obj, tgt);
}

bool QmlController::exportCsv(const QString& path) {
    auto* c = current();
    if (!c || !c->model) return false;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
    QTextStream out(&f);
    QStringList hdr;
    for (int col = 0; col < c->model->columnCount(); ++col)
        hdr << c->model->headerData(col, Qt::Horizontal, Qt::DisplayRole).toString();
    out << hdr.join(',') << "\n";
    for (int r = 0; r < c->model->rowCount(); ++r) {
        QStringList row;
        for (int col = 0; col < c->model->columnCount(); ++col) {
            QString v = c->model->data(c->model->index(r, col), Qt::DisplayRole).toString();
            v.replace('"', """");
            row << ("\"" + v + "\"");
        }
        out << row.join(',') << "\n";
    }
    return true;
}

QString QmlController::openFileDialog() {
    QStringList cmd = {"zenity", "--file-selection", "--title=Open CHL file", "--file-filter=CHL files (*.chl *.CHL) | *.chl *.CHL", "--file-filter=All files | *"};
    QProcess p; p.start(cmd[0], cmd.mid(1));
    if (p.waitForFinished(30000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0)
        return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    cmd = {"kdialog", "--getopenfilename", QDir::homePath(), "CHL files (*.chl *.CHL)|All files (*)"};
    p.start(cmd[0], cmd.mid(1));
    if (p.waitForFinished(30000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0)
        return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    return {};
}

QString QmlController::saveFileDialog() {
    QString start = filePath().isEmpty() ? QDir::homePath() + "/Untitled.chl" : filePath();
    QStringList cmd = {"zenity", "--file-selection", "--save", "--confirm-overwrite", "--title=Save CHL file", "--filename=" + start, "--file-filter=CHL files (*.chl *.CHL) | *.chl *.CHL"};
    QProcess p; p.start(cmd[0], cmd.mid(1));
    if (p.waitForFinished(30000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0)
        return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    cmd = {"kdialog", "--getsavefilename", start, "CHL files (*.chl *.CHL)|All files (*)"};
    p.start(cmd[0], cmd.mid(1));
    if (p.waitForFinished(30000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0)
        return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    return {};
}

QString QmlController::exportFileDialog() {
    QString start = filePath();
    start.replace(QRegularExpression("\\.chl$", QRegularExpression::CaseInsensitiveOption), ".csv");
    if (start.isEmpty()) start = QDir::homePath() + "/channels.csv";
    QStringList cmd = {"zenity", "--file-selection", "--save", "--confirm-overwrite", "--title=Export CSV", "--filename=" + start, "--file-filter=CSV files (*.csv) | *.csv"};
    QProcess p; p.start(cmd[0], cmd.mid(1));
    if (p.waitForFinished(30000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0)
        return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    cmd = {"kdialog", "--getsavefilename", start, "CSV files (*.csv)|All files (*)"};
    p.start(cmd[0], cmd.mid(1));
    if (p.waitForFinished(30000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0)
        return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    return {};
}
QString QmlController::validate() { auto* c = current(); return c && c->doc ? c->doc->validate().join('\n') : QString(); }
void QmlController::reload() { auto* c = current(); if (c && !c->doc->path.isEmpty()) { QString p = c->doc->path; c->doc = ChlDocument::load(p); rebuild(); } }
QVariantMap QmlController::t2miSummaryMap() { return {}; }

// Signals needed
