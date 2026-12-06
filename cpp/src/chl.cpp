#include "chl.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSet>
#include <algorithm>

namespace {
const QString TYPE_INDEX = QStringLiteral("index");
const QString TYPE_FAV = QStringLiteral("fav");
const QString TYPE_SAT = QStringLiteral("sat");
const QString TYPE_TP = QStringLiteral("tp");
const QString TYPE_CH = QStringLiteral("ch");

int typeRank(const JObjectPtr& object) {
    const QString type = object ? object->type() : QString();
    if (type == TYPE_INDEX) return 0;
    if (type == TYPE_FAV) return 1;
    if (type == TYPE_SAT) return 2;
    if (type == TYPE_TP) return 3;
    if (type == TYPE_CH) return 4;
    return 9;
}

QString channelServiceId(const JObjectPtr& channel) {
    if (!channel) return {};
    const qlonglong tpIndex = channel->integer("TPIndex", -1);
    const JValue* sidValue = channel->get("SID");
    const qlonglong sid = sidValue ? sidValue->toInt(-1) : -1;
    if (tpIndex < 0 || sid < 0) return {};
    return QStringLiteral("%1-%2").arg(tpIndex).arg(sid);
}

qlonglong parseAngle(const JValue* value) {
    if (!value || value->isNull()) return 0;
    return value->toInt(0);
}
} // namespace

ChlDocument::ChlDocument(const QVector<JObjectPtr>& objects, const QString& path)
    : objects(objects), path(path) {
    reindex();
}

std::shared_ptr<ChlDocument> ChlDocument::empty() {
    auto doc = std::make_shared<ChlDocument>();
    auto index = std::make_shared<JObject>();
    index->set("Type", jv(TYPE_INDEX));
    index->set("Ver", jv(1));
    index->set("Sat", jv(0));
    index->set("TP", jv(0));
    index->set("ChTV", jv(0));
    index->set("CHRadio", jv(0));
    index->set("FAV", jv(0));
    doc->objects.append(index);
    doc->reindex();
    return doc;
}

std::shared_ptr<ChlDocument> ChlDocument::load(const QString& path, QString* error) {
    if (error) error->clear();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = file.errorString();
        return {};
    }
    const QByteArray bytes = file.readAll();
    file.close();
    const bool bom = bytes.startsWith("\xEF\xBB\xBF");
    QString text = QString::fromUtf8(bytes);
    if (!text.isEmpty() && text.at(0) == QChar(0xfeff)) text.remove(0, 1);
    QString parseError;
    QVector<JObjectPtr> objects = parseJsonStream(text, &parseError);
    if (!parseError.isEmpty()) {
        if (error) *error = QStringLiteral("Invalid JSON near character %1: %2").arg(parseError).arg(parseError);
        return {};
    }
    auto doc = std::make_shared<ChlDocument>(objects, path);
    doc->hadBom = bom;
    return doc;
}

QString ChlDocument::name() const {
    return path.isEmpty() ? QStringLiteral("Untitled.chl") : QFileInfo(path).fileName();
}

void ChlDocument::reindex() {
    indexObject.reset();
    favs.clear();
    sats.clear();
    tps.clear();
    channels.clear();
    satByIndex.clear();
    tpByIndex.clear();

    for (const JObjectPtr& object : objects) {
        if (!object) continue;
        const QString kind = object->type();
        if (kind == TYPE_INDEX) {
            if (!indexObject) indexObject = object;
        } else if (kind == TYPE_FAV) {
            favs.append(object);
        } else if (kind == TYPE_SAT) {
            sats.append(object);
        } else if (kind == TYPE_TP) {
            tps.append(object);
        } else if (kind == TYPE_CH) {
            channels.append(object);
        }
    }
    if (!indexObject) {
        indexObject = std::make_shared<JObject>();
        indexObject->set("Type", jv(TYPE_INDEX));
        indexObject->set("Ver", jv(1));
        indexObject->set("Sat", jv(0));
        indexObject->set("TP", jv(0));
        indexObject->set("ChTV", jv(0));
        indexObject->set("CHRadio", jv(0));
        indexObject->set("FAV", jv(0));
        objects.prepend(indexObject);
    }
    for (const JObjectPtr& sat : sats) satByIndex.insert(sat->integer("Index", -1), sat);
    for (const JObjectPtr& tp : tps) tpByIndex.insert(tp->integer("Index", -1), tp);
}

void ChlDocument::syncIndex() {
    if (!indexObject) reindex();
    if (!indexObject) return;
    qlonglong tv = 0, radio = 0;
    for (const JObjectPtr& channel : channels) {
        if (channel->string("TVType") == TV) ++tv;
        else if (channel->string("TVType") == RADIO) ++radio;
    }
    indexObject->set("Sat", jv(sats.size()));
    indexObject->set("TP", jv(tps.size()));
    indexObject->set("ChTV", jv(tv));
    indexObject->set("CHRadio", jv(radio));
    indexObject->set("FAV", jv(favs.size()));
}

bool ChlDocument::save(const QString& target, QString* error) {
    if (error) error->clear();
    if (target.isEmpty()) {
        if (error) *error = QStringLiteral("No destination path specified");
        return false;
    }
    syncIndex();
    const QString text = dumpJsonObjects(objects, hadBom);
    QSaveFile file(target);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    const QByteArray bytes = text.toUtf8();
    if (file.write(bytes) != bytes.size()) {
        if (error) *error = file.errorString();
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        if (error) *error = file.errorString();
        return false;
    }
    path = target;
    return true;
}

QString ChlDocument::satName(const JObjectPtr& tp) const {
    if (!tp) return QStringLiteral("—");
    const JObjectPtr sat = satByIndex.value(tp->integer("SatIndex", -1));
    return sat ? sat->string("Name", QStringLiteral("—")) : QStringLiteral("—");
}

JObjectPtr ChlDocument::tpForChannel(const JObjectPtr& channel) const {
    if (!channel) return {};
    return tpByIndex.value(channel->integer("TPIndex", -1));
}

QString ChlDocument::channelLocation(const JObjectPtr& channel) const {
    const JObjectPtr tp = tpForChannel(channel);
    return tp ? transponderLabel(tp, satName(tp)) : QStringLiteral("—");
}

qlonglong ChlDocument::nextIndex(const QString& kind) const {
    qlonglong maximum = -1;
    for (const JObjectPtr& channel : channels) {
        if (channel->string("TVType") != kind) continue;
        const qlonglong value = channel->integer("Index", -1);
        if (value > maximum) maximum = value;
    }
    return maximum + 1;
}

int ChlDocument::normalizeIndexes() {
    QHash<QString, qlonglong> counters{{TV, 0}, {RADIO, 0}};
    int changed = 0;
    for (const JObjectPtr& channel : channels) {
        const QString kind = channel->string("TVType", TV);
        if (!counters.contains(kind)) continue;
        const qlonglong next = counters[kind]++;
        if (channel->integer("Index", -1) != next) {
            channel->set("Index", jv(next));
            ++changed;
        }
    }
    if (changed) reindex();
    return changed;
}

QStringList ChlDocument::validate() const {
    QStringList issues;
    QHash<QString, int> seen;
    QHash<QString, QSet<qlonglong>> channelIndexes;
    QHash<QString, QSet<QString>> channelServiceIds;
    for (const JObjectPtr& channel : channels) {
        const QString kind = channel->string("TVType", TV);
        const qlonglong index = channel->integer("Index", -1);
        channelIndexes[kind].insert(index);
        const QString serviceId = channelServiceId(channel);
        if (!serviceId.isEmpty()) channelServiceIds[kind].insert(serviceId);
        const QString key = kind + "|" + QString::number(index);
        seen[key] += 1;
        if (!tpByIndex.contains(channel->integer("TPIndex", -1))) {
            issues.append(QStringLiteral("[error] %1: missing transponder #%2")
                              .arg(channel->string("Name", "?"))
                              .arg(channel->integer("TPIndex", -1)));
        }
    }
    for (auto it = seen.cbegin(); it != seen.cend(); ++it) {
        if (it.value() > 1) {
            const QStringList parts = it.key().split('|');
            issues.append(QStringLiteral("[error] Duplicate %1 index %2 (%3 channels)")
                              .arg(parts.value(0), parts.value(1))
                              .arg(it.value()));
        }
    }
    QSet<qlonglong> satIndexes;
    for (const JObjectPtr& sat : sats) {
        const qlonglong index = sat->integer("Index", -1);
        if (satIndexes.contains(index)) {
            issues.append(QStringLiteral("[error] Duplicate satellite index %1").arg(index));
        }
        satIndexes.insert(index);
    }
    QSet<qlonglong> tpIndexes;
    qlonglong tvCount = 0;
    qlonglong radioCount = 0;
    for (const JObjectPtr& channel : channels) {
        const QString kind = channel->string("TVType", TV);
        if (kind == TV) ++tvCount;
        else if (kind == RADIO) ++radioCount;
    }
    for (const JObjectPtr& tp : tps) {
        const qlonglong index = tp->integer("Index", -1);
        if (tpIndexes.contains(index)) {
            issues.append(QStringLiteral("[error] Duplicate transponder index %1").arg(index));
        }
        tpIndexes.insert(index);
        if (!satByIndex.contains(tp->integer("SatIndex", -1))) {
            issues.append(QStringLiteral("[error] TP #%1: missing satellite #%2")
                              .arg(index)
                              .arg(tp->integer("SatIndex", -1)));
        }
    }
    for (const JObjectPtr& fav : favs) {
        const QString favName = fav->string("Name", QStringLiteral("Favourite"));
        const qlonglong favIndex = fav->integer("Index", -1);
        const auto validateFavoriteRefs = [&](const QString& key, const QString& kind) {
            const JValue* refs = fav->get(key);
            if (!refs || !refs->isArray()) return;
            QSet<QString> checkedRefs;
            for (const JValue& item : refs->items()) {
                const QString raw = item.toString().trimmed();
                if (checkedRefs.contains(raw)) continue;
                checkedRefs.insert(raw);
                const QStringList parts = raw.split('-', Qt::KeepEmptyParts);
                if (parts.size() == 2) {
                    bool tpOk = false;
                    bool sidOk = false;
                    const qlonglong tpIndex = parts[0].toLongLong(&tpOk);
                    const qlonglong sid = parts[1].toLongLong(&sidOk);
                    if (tpOk && sidOk && tpIndex >= 0 && sid >= 0) {
                        const QString serviceId = QStringLiteral("%1-%2").arg(tpIndex).arg(sid);
                        if (!channelServiceIds[kind].contains(serviceId)) {
                            issues.append(QStringLiteral("[error] Favourite \"%1\" (#%2): missing %3 channel TP #%4 / SID %5")
                                              .arg(favName).arg(favIndex).arg(kind)
                                              .arg(tpIndex).arg(sid));
                        }
                        continue;
                    }
                }

                bool indexOk = false;
                const qlonglong ref = raw.toLongLong(&indexOk);
                if (indexOk && ref >= 0) {
                    if (!channelIndexes[kind].contains(ref)) {
                        issues.append(QStringLiteral("[error] Favourite \"%1\" (#%2): missing %3 channel #%4")
                                          .arg(favName).arg(favIndex).arg(kind).arg(ref));
                    }
                } else {
                    issues.append(QStringLiteral("[error] Favourite \"%1\" (#%2): invalid %3 channel reference \"%4\"")
                                      .arg(favName).arg(favIndex).arg(kind).arg(raw));
                }
            }
        };
        validateFavoriteRefs("TVChs", TV);
        validateFavoriteRefs("RadioChs", RADIO);
    }
    // The index header must stay in sync with the real object counts.
    if (indexObject) {
        if (const JValue* value = indexObject->get("Sat")) {
            const qlonglong declared = value->isNull() ? 0 : value->toInt(0);
            if (declared != static_cast<qlonglong>(sats.size())) {
                issues.append(QStringLiteral("[warning] Index header: satellite count mismatch (declared %1, actual %2)")
                                  .arg(declared).arg(sats.size()));
            }
        }
        if (const JValue* value = indexObject->get("TP")) {
            const qlonglong declared = value->isNull() ? 0 : value->toInt(0);
            if (declared != static_cast<qlonglong>(tps.size())) {
                issues.append(QStringLiteral("[warning] Index header: transponder count mismatch (declared %1, actual %2)")
                                  .arg(declared).arg(tps.size()));
            }
        }
        if (const JValue* value = indexObject->get("ChTV")) {
            const qlonglong declared = value->isNull() ? 0 : value->toInt(0);
            if (declared != tvCount) {
                issues.append(QStringLiteral("[warning] Index header: TV channel count mismatch (declared %1, actual %2)")
                                  .arg(declared).arg(tvCount));
            }
        }
        if (const JValue* value = indexObject->get("CHRadio")) {
            const qlonglong declared = value->isNull() ? 0 : value->toInt(0);
            if (declared != radioCount) {
                issues.append(QStringLiteral("[warning] Index header: Radio channel count mismatch (declared %1, actual %2)")
                                  .arg(declared).arg(radioCount));
            }
        }
        if (const JValue* value = indexObject->get("FAV")) {
            const qlonglong declared = value->isNull() ? 0 : value->toInt(0);
            if (declared != static_cast<qlonglong>(favs.size())) {
                issues.append(QStringLiteral("[warning] Index header: favourite count mismatch (declared %1, actual %2)")
                                  .arg(declared).arg(favs.size()));
            }
        }
    }
    return issues;
}

int ChlDocument::insertionIndex(const JObjectPtr& object) const {
    const int rank = typeRank(object);
    for (int i = 0; i < objects.size(); ++i) {
        if (typeRank(objects[i]) > rank) return i;
    }
    return objects.size();
}

void ChlDocument::addObject(const JObjectPtr& object) {
    objects.insert(insertionIndex(object), object);
    reindex();
}

void ChlDocument::removeObjects(const QVector<JObjectPtr>& targets) {
    QSet<JObject*> wanted;
    for (const JObjectPtr& object : targets) wanted.insert(object.get());
    QVector<JObjectPtr> kept;
    kept.reserve(objects.size());
    for (const JObjectPtr& object : objects) {
        if (!wanted.contains(object.get())) kept.append(object);
    }
    objects = kept;
    reindex();
}

int ChlDocument::objectIndex(const JObjectPtr& object) const {
    for (int i = 0; i < objects.size(); ++i)
        if (objects[i].get() == object.get()) return i;
    return -1;
}

void ChlDocument::moveObject(const JObjectPtr& object, const JObjectPtr& target) {
    if (!object || object.get() == target.get()) return;
    const int source = objectIndex(object);
    const int destination = objectIndex(target);
    if (source < 0 || destination < 0) return;
    objects.removeAt(source);
    const int targetAfterRemoval = objectIndex(target);
    if (targetAfterRemoval < 0) return;
    objects.insert(targetAfterRemoval, object);
    reindex();
}

JObjectPtr ChlDocument::newChannel(const QString& kind) const {
    auto object = std::make_shared<JObject>();
    object->set("dataPidSid", jvNull());
    object->set("Type", jv(TYPE_CH));
    object->set("TVType", jv(kind));
    object->set("Index", jv(nextIndex(kind)));
    const qlonglong tp = tpByIndex.isEmpty() ? 0 : tpByIndex.constBegin().key();
    object->set("TPIndex", jv(tp));
    object->set("SID", jv(QStringLiteral("0")));
    object->set("Name", jv(QStringLiteral("New channel")));
    object->set("VideoPID", jv(8191));
    object->set("PcrPID", jv(8191));
    object->set("PmtPID", jv(8191));
    object->set("TTXPID", jv(8191));
    object->set("Provider", jv(QString()));
    object->set("CA", jv(0));
    object->set("Lock", jv(0));
    object->set("Skip", jv(0));
    object->set("Hide", jv(0));
    object->set("VideoType", jv(QStringLiteral("H264")));
    object->set("t2miPg", jv(0));
    object->set("t2miPlpId", jv(0));
    object->set("t2miPayloadPid", jv(0));
    object->set("Audio", JValue::arrayValue());
    object->set("Sub", JValue::arrayValue());
    object->set("sattv", jvNull());
    object->set("data_pid", jvNull());
    object->set("PvtPID", jvNull());
    object->set("CaSystemIdList", jvNull());
    return object;
}

JObjectPtr ChlDocument::newSatellite() const {
    auto object = std::make_shared<JObject>();
    qlonglong maximum = -1;
    for (const JObjectPtr& sat : sats) maximum = std::max(maximum, sat->integer("Index", -1));
    object->set("Type", jv(TYPE_SAT));
    object->set("Index", jv(maximum + 1));
    object->set("Name", jv(QStringLiteral("New satellite")));
    object->set("Angle", jv(QStringLiteral("0")));
    object->set("Band", jv(QStringLiteral("KU")));
    return object;
}

JObjectPtr ChlDocument::newTransponder() const {
    auto object = std::make_shared<JObject>();
    qlonglong maximum = -1;
    for (const JObjectPtr& tp : tps) maximum = std::max(maximum, tp->integer("Index", -1));
    const qlonglong sat = satByIndex.isEmpty() ? 0 : satByIndex.constBegin().key();
    object->set("Type", jv(TYPE_TP));
    object->set("Index", jv(maximum + 1));
    object->set("SatIndex", jv(sat));
    object->set("Freq", jv(QStringLiteral("10729")));
    object->set("SR", jv(QStringLiteral("27500")));
    object->set("Pol", jv(QStringLiteral("H")));
    object->set("FEC", jv(QStringLiteral("auto")));
    object->set("plsNumber", jv(qlonglong(DEFAULT_PLS)));
    object->set("msTp", jv(0));
    object->set("msIsid", jv(0));
    object->set("tsnTp", jv(0));
    object->set("tsnId", jv(0));
    return object;
}

JObjectPtr ChlDocument::newFavorite() const {
    auto object = std::make_shared<JObject>();
    object->set("Type", jv(TYPE_FAV));
    object->set("Index", jv(favs.size()));
    object->set("Name", jv(QStringLiteral("Favourite %1").arg(favs.size() + 1)));
    object->set("TVChs", JValue::arrayValue());
    object->set("RadioChs", JValue::arrayValue());
    return object;
}

QString formatSatAngle(const JValue* value) {
    if (!value || value->isNull() || value->toString().isEmpty()) return QStringLiteral("—");
    if (value->isString()) {
        bool ok = false;
        const qlonglong angle = value->toString().trimmed().toLongLong(&ok);
        if (!ok) return value->toString();
        return formatSatAngle(QString::number(angle));
    }
    const qlonglong angle = value->toInt(0);
    if (angle > 1800) return QString::number((3600 - angle) / 10.0, 'f', 1) + " W";
    return QString::number(angle / 10.0, 'f', 1) + " E";
}

QString formatSatAngle(const QString& value) {
    if (value.trimmed().isEmpty()) return QStringLiteral("—");
    bool ok = false;
    const qlonglong angle = value.trimmed().toLongLong(&ok);
    if (!ok) return value;
    if (angle > 1800) return QString::number((3600 - angle) / 10.0, 'f', 1) + " W";
    return QString::number(angle / 10.0, 'f', 1) + " E";
}

bool isMultistream(const JObjectPtr& tp) {
    if (!tp) return false;
    qlonglong pls = DEFAULT_PLS;
    if (const JValue* value = tp->get("plsNumber")) {
        pls = value->isNull() ? 0 : value->toInt(0);
    }
    if (pls != DEFAULT_PLS) return true;
    for (const QString& key : {QStringLiteral("msTp"), QStringLiteral("msIsid"),
                               QStringLiteral("tsnTp"), QStringLiteral("tsnId")}) {
        if (tp->integer(key, 0) != 0) return true;
    }
    return false;
}

QString multistreamSummary(const JObjectPtr& tp) {
    if (!tp) return QStringLiteral("—");
    qlonglong pls = DEFAULT_PLS;
    if (const JValue* value = tp->get("plsNumber")) pls = value->isNull() ? 0 : value->toInt(0);
    const qlonglong msTp = tp->integer("msTp", 0);
    const qlonglong msIsid = tp->integer("msIsid", 0);
    const qlonglong tsnTp = tp->integer("tsnTp", 0);
    const qlonglong tsnId = tp->integer("tsnId", 0);
    const bool hasMs = msTp != 0 || msIsid != 0 || tsnTp != 0 || tsnId != 0;
    QStringList parts;
    // The receiver stores the physical-layer scrambling sequence in plsNumber.
    // 262142 is the "not multistream" default.  A real multistream stream can
    // legitimately use PLS 0 together with MS/ISID/TSN, so show PLS whenever it
    // differs from the default OR when other multistream fields are present.
    if (pls != DEFAULT_PLS || hasMs) parts.append(QStringLiteral("PLS %1").arg(pls));
    if (msTp) parts.append(QStringLiteral("MS %1").arg(msTp));
    if (msIsid) parts.append(QStringLiteral("ISID %1").arg(msIsid));
    if (tsnTp || tsnId) parts.append(QStringLiteral("TSN %1/%2").arg(tsnTp).arg(tsnId));
    return parts.isEmpty() ? QStringLiteral("—") : parts.join(QStringLiteral(" · "));
}

T2MiInfo t2miInfo(const std::shared_ptr<ChlDocument>& doc, const JObjectPtr& tp) {
    T2MiInfo info;
    if (!doc || !tp) return info;
    const qlonglong index = tp->integer("Index", -1);
    for (const JObjectPtr& channel : doc->channels) {
        if (channel->integer("TPIndex", -1) != index) continue;
        info.channels.append(channel);
        if (channel->integer("t2miPg", 0) || channel->integer("t2miPlpId", 0)) {
            if (info.active.isEmpty()) {
                info.pg = channel->integer("t2miPg", 0);
                info.plp = channel->integer("t2miPlpId", 0);
                info.pid = channel->integer("t2miPayloadPid", 0);
            }
            info.active.append(channel);
        }
    }
    info.count = info.active.size();
    return info;
}

QString t2miSummary(const T2MiInfo& info) {
    if (info.count == 0) return QStringLiteral("—");
    return QStringLiteral("%1 ch · PG %2 · PLP %3 · PID %4")
        .arg(info.count)
        .arg(info.pg)
        .arg(info.plp)
        .arg(info.pid);
}

QString channelT2miSummary(const JObjectPtr& channel) {
    if (!channel) return QStringLiteral("—");
    const qlonglong pg = channel->integer("t2miPg", 0);
    const qlonglong plp = channel->integer("t2miPlpId", 0);
    const qlonglong pid = channel->integer("t2miPayloadPid", 0);
    // CHMax writes PG/PLP as zero for channels that are not carried in a T2-MI
    // stream; a payload PID on its own (usually 8191/65535) is just a default.
    if (!pg && !plp) return QStringLiteral("—");
    return QStringLiteral("PG %1 · PLP %2 · PID %3").arg(pg).arg(plp).arg(pid);
}

QString transponderLabel(const JObjectPtr& tp, const QString& satName) {
    if (!tp) return QStringLiteral("—");
    const QString label = QStringLiteral("%1 %2 %3")
                              .arg(tp->string("Freq", "?"),
                                   tp->string("Pol"),
                                   tp->string("SR", "?"));
    return satName.isEmpty() ? label : satName + QStringLiteral(" · ") + label;
}

QString displayValue(const JObjectPtr& object, const QString& key) {
    if (!object) return {};
    const JValue* value = object->get(key);
    return value ? value->toDisplayString() : QString();
}

qlonglong intValue(const JObjectPtr& object, const QString& key, qlonglong fallback) {
    return object ? object->integer(key, fallback) : fallback;
}

QString stringValue(const JObjectPtr& object, const QString& key, const QString& fallback) {
    return object ? object->string(key, fallback) : fallback;
}
