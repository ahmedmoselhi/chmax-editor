#pragma once

#include "json.h"

#include <QHash>
#include <QSet>
#include <QString>
#include <QVector>
#include <memory>

constexpr qlonglong DEFAULT_PLS = 262142;
const QString TV = QStringLiteral("TV");
const QString RADIO = QStringLiteral("Radio");

struct T2MiInfo {
    int count = 0;
    QVector<JObjectPtr> channels;
    QVector<JObjectPtr> active;
    qlonglong pg = 0;
    qlonglong plp = 0;
    qlonglong pid = 0;
};

struct ChlDocument {
    QVector<JObjectPtr> objects;
    QString path;
    bool hadBom = false;

    JObjectPtr indexObject;
    QVector<JObjectPtr> favs;
    QVector<JObjectPtr> sats;
    QVector<JObjectPtr> tps;
    QVector<JObjectPtr> channels;
    QHash<qlonglong, JObjectPtr> satByIndex;
    QHash<qlonglong, JObjectPtr> tpByIndex;

    ChlDocument() = default;
    explicit ChlDocument(const QVector<JObjectPtr>& objects, const QString& path = {});

    static std::shared_ptr<ChlDocument> load(const QString& path, QString* error = nullptr);
    static std::shared_ptr<ChlDocument> empty();

    QString name() const;
    void reindex();
    void syncIndex();
    bool save(const QString& target, QString* error = nullptr);

    QString satName(const JObjectPtr& tp) const;
    JObjectPtr tpForChannel(const JObjectPtr& channel) const;
    QString channelLocation(const JObjectPtr& channel) const;
    qlonglong nextIndex(const QString& kind = TV) const;
    int normalizeIndexes();
    QStringList validate() const;

    int insertionIndex(const JObjectPtr& object) const;
    void addObject(const JObjectPtr& object);
    void removeObjects(const QVector<JObjectPtr>& objects);
    int objectIndex(const JObjectPtr& object) const;
    void moveObject(const JObjectPtr& object, const JObjectPtr& target);

    JObjectPtr newChannel(const QString& kind = TV) const;
    JObjectPtr newSatellite() const;
    JObjectPtr newTransponder() const;
    JObjectPtr newFavorite() const;
};

QString formatSatAngle(const JValue* value);
QString formatSatAngle(const QString& value);
bool isMultistream(const JObjectPtr& tp);
QString multistreamSummary(const JObjectPtr& tp);
T2MiInfo t2miInfo(const std::shared_ptr<ChlDocument>& doc, const JObjectPtr& tp);
QString t2miSummary(const T2MiInfo& info);
QString channelT2miSummary(const JObjectPtr& channel);
QString transponderLabel(const JObjectPtr& tp, const QString& satName = {});

QString displayValue(const JObjectPtr& object, const QString& key);
qlonglong intValue(const JObjectPtr& object, const QString& key, qlonglong fallback = 0);
QString stringValue(const JObjectPtr& object, const QString& key, const QString& fallback = {});
