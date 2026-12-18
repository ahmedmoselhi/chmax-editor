#include "qmlcontroller.h"

#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QDir>
#include <QRegularExpression>
#include <QSet>
#include <QSettings>
#include <QFileDialog>
#include <QDirIterator>
#include <QBuffer>
#include <QImage>
#include <QImageReader>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QCoreApplication>
#include <QStandardPaths>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QUuid>
#include <QTimer>
#include <algorithm>

#ifdef Q_OS_WIN
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#endif

namespace {

const QSet<QString>& piconImageExtensions() {
    static const QSet<QString> extensions{
        QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"),
        QStringLiteral("bmp"), QStringLiteral("webp")};
    return extensions;
}

bool isPiconImageFile(const QFileInfo& info) {
    const QString suffix = info.suffix().toCaseFolded();
    if (!suffix.isEmpty()) return piconImageExtensions().contains(suffix);
    return !QImageReader(info.filePath()).format().isEmpty();
}

struct LyngsatLogoEntry {
    QString name;
    QString normalizedName;
    QString logoPath;
};

QString decodeHtmlEntities(QString text) {
    static const QRegularExpression numericEntity(
        QStringLiteral("&#(x?)([0-9a-fA-F]+);"));
    int offset = 0;
    while (true) {
        const QRegularExpressionMatch match = numericEntity.match(text, offset);
        if (!match.hasMatch()) break;
        bool ok = false;
        const uint value = match.captured(2).toUInt(
            &ok, match.captured(1).isEmpty() ? 10 : 16);
        if (!ok || value == 0 || value > 0x10ffff) {
            offset = match.capturedEnd();
            continue;
        }
        const char32_t code = static_cast<char32_t>(value);
        const QString replacement = QString::fromUcs4(&code, 1);
        text.replace(match.capturedStart(), match.capturedLength(), replacement);
        offset = match.capturedStart() + replacement.size();
    }
    text.replace(QStringLiteral("&amp;"), QStringLiteral("&"));
    text.replace(QStringLiteral("&lt;"), QStringLiteral("<"));
    text.replace(QStringLiteral("&gt;"), QStringLiteral(">"));
    text.replace(QStringLiteral("&quot;"), QStringLiteral("\""));
    text.replace(QStringLiteral("&apos;"), QStringLiteral("'"));
    text.replace(QStringLiteral("&nbsp;"), QStringLiteral(" "));
    return text;
}

QString lyngsatNormalizedName(const QString& name) {
    QString normalized;
    normalized.reserve(name.size());
    for (const QChar c : name) {
        if (c.isLetterOrNumber()) normalized.append(c.toCaseFolded());
    }
    return normalized;
}

QString lyngsatNormalizedNameWithoutQuality(const QString& normalized) {
    static const QStringList suffixes{
        QStringLiteral("uhd"), QStringLiteral("fhd"), QStringLiteral("hd"),
        QStringLiteral("sd"), QStringLiteral("hevc"), QStringLiteral("h265"),
        QStringLiteral("h264"), QStringLiteral("4k"), QStringLiteral("8k")};
    QString result = normalized;
    bool changed = true;
    while (changed) {
        changed = false;
        for (const QString& suffix : suffixes) {
            if (result.size() > suffix.size() && result.endsWith(suffix)) {
                result.chop(suffix.size());
                changed = true;
            }
        }
    }
    return result;
}

QVector<LyngsatLogoEntry> parseLyngsatLogoPage(const QByteArray& html) {
    static const QRegularExpression entryPattern(
        QStringLiteral("<font[^>]*\\bsize\\s*=\\s*[\"']?2[\"']?[^>]*>\\s*"
                       "(?:<a[^>]*>)?([^<]+?)(?:</a>)?\\s*</font>\\s*<br\\s*/?\\s*>\\s*"
                       "<img[^>]*\\bsrc\\s*=\\s*[\"']([^\"']+)[\"']"),
        QRegularExpression::CaseInsensitiveOption);
    QVector<LyngsatLogoEntry> entries;
    const QString text = QString::fromUtf8(html);
    QRegularExpressionMatchIterator it = entryPattern.globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        LyngsatLogoEntry entry;
        entry.name = decodeHtmlEntities(match.captured(1)).trimmed();
        entry.normalizedName = lyngsatNormalizedName(entry.name);
        entry.logoPath = match.captured(2).trimmed();
        if (entry.name.isEmpty() || entry.logoPath.isEmpty() || entry.normalizedName.isEmpty())
            continue;
        entries.append(entry);
    }
    return entries;
}

QString absoluteLyngsatUrl(const QString& path) {
    if (path.startsWith(QStringLiteral("http://")) || path.startsWith(QStringLiteral("https://")))
        return path;
    if (path.startsWith(QStringLiteral("//")))
        return QStringLiteral("https:") + path;
    if (path.startsWith(QLatin1Char('/')))
        return QStringLiteral("https://www.lyngsat.com") + path;
    return QStringLiteral("https://www.lyngsat.com/") + path;
}

QStringList lyngsatNameTokens(const QString& name) {
    static const QSet<QString> qualityTokens{
        QStringLiteral("hd"), QStringLiteral("fhd"), QStringLiteral("uhd"),
        QStringLiteral("sd"), QStringLiteral("hevc"), QStringLiteral("h264"),
        QStringLiteral("h265"), QStringLiteral("mpeg2"), QStringLiteral("mpeg4"),
        QStringLiteral("avc"), QStringLiteral("4k"), QStringLiteral("8k"),
        QStringLiteral("1080p"), QStringLiteral("720p"), QStringLiteral("2160p")};
    static const QSet<QString> trailingNoise{
        QStringLiteral("tv"), QStringLiteral("television"), QStringLiteral("channel"),
        QStringLiteral("network"), QStringLiteral("sat"), QStringLiteral("satellite")};

    QStringList tokens;
    QString current;
    auto flush = [&]() {
        if (current.isEmpty()) return;
        QString token = current.toCaseFolded();
        current.clear();
        if (qualityTokens.contains(token)) return;
        const QString withoutQuality = lyngsatNormalizedNameWithoutQuality(token);
        if (!withoutQuality.isEmpty()) token = withoutQuality;
        if (token.isEmpty() || qualityTokens.contains(token)) return;
        tokens.append(token);
    };
    for (const QChar c : name) {
        if (c.isLetterOrNumber()) current.append(c);
        else flush();
    }
    flush();

    // "2M TV" and "2M MAROC HD" share the distinctive "2M" brand once the
    // generic trailing "TV" token is ignored.
    while (tokens.size() > 1 && trailingNoise.contains(tokens.last())) {
        QStringList candidate = tokens;
        candidate.removeLast();
        bool hasLetter = false;
        for (const QString& token : candidate) {
            for (const QChar c : token) {
                if (c.isLetter()) { hasLetter = true; break; }
            }
            if (hasLetter) break;
        }
        if (!hasLetter) break;
        tokens = candidate;
    }
    return tokens;
}

bool lyngsatPartialTokensUsable(const QStringList& tokens) {
    static const QSet<QString> noiseTokens{
        QStringLiteral("tv"), QStringLiteral("television"), QStringLiteral("channel"),
        QStringLiteral("network"), QStringLiteral("sat"), QStringLiteral("satellite")};
    if (tokens.isEmpty()) return false;
    int characters = 0;
    bool hasLetter = false;
    bool hasInformativeToken = false;
    for (const QString& token : tokens) {
        characters += token.size();
        if (!noiseTokens.contains(token)) hasInformativeToken = true;
        for (const QChar c : token) {
            if (c.isLetter()) { hasLetter = true; break; }
        }
    }
    return characters >= 2 && hasLetter && hasInformativeToken;
}

int lyngsatCommonPrefixLength(const QStringList& a, const QStringList& b) {
    const int count = std::min(a.size(), b.size());
    int common = 0;
    while (common < count && a.at(common) == b.at(common)) ++common;
    return common;
}

const LyngsatLogoEntry* findLyngsatEntry(const QVector<LyngsatLogoEntry>& entries,
                                         const QString& channelName) {
    // 1. Exact (case-insensitive) name match.
    for (const LyngsatLogoEntry& entry : entries) {
        if (QString::compare(entry.name, channelName, Qt::CaseInsensitive) == 0)
            return &entry;
    }

    // 2. Letters/digits-only comparison: "RTP1" matches "RTP 1".
    const QString normalized = lyngsatNormalizedName(channelName);
    if (!normalized.isEmpty()) {
        for (const LyngsatLogoEntry& entry : entries) {
            if (entry.normalizedName == normalized) return &entry;
        }
    }

    // 3. Ignore quality suffixes such as "HD" or "UHD".
    const QString withoutQuality = lyngsatNormalizedNameWithoutQuality(normalized);
    if (!withoutQuality.isEmpty() && withoutQuality != normalized) {
        for (const LyngsatLogoEntry& entry : entries) {
            if (lyngsatNormalizedNameWithoutQuality(entry.normalizedName) == withoutQuality)
                return &entry;
        }
    }

    // 4. Conservative partial match: one name's meaningful tokens are a
    //    prefix of the other's, e.g. "2M MAROC HD" -> "2M TV".
    const QStringList channelTokens = lyngsatNameTokens(channelName);
    if (channelTokens.isEmpty()) return nullptr;
    const LyngsatLogoEntry* bestPartial = nullptr;
    int bestCommon = 0;
    int bestExtra = 0;
    for (const LyngsatLogoEntry& entry : entries) {
        const QStringList entryTokens = lyngsatNameTokens(entry.name);
        if (entryTokens.isEmpty()) continue;
        const int common = lyngsatCommonPrefixLength(channelTokens, entryTokens);
        if (common == 0) continue;
        const int shorterLength = std::min(channelTokens.size(), entryTokens.size());
        if (common != shorterLength) continue;
        const QStringList& shorter = channelTokens.size() <= entryTokens.size()
            ? channelTokens : entryTokens;
        if (!lyngsatPartialTokensUsable(shorter)) continue;
        const int extra = std::max(channelTokens.size(), entryTokens.size()) - common;
        if (!bestPartial || common > bestCommon
            || (common == bestCommon && extra < bestExtra)) {
            bestPartial = &entry;
            bestCommon = common;
            bestExtra = extra;
        }
    }
    return bestPartial;
}

struct Enigma2PiconReference {
    qlonglong serviceType = -1;
    qlonglong sid = -1;
    qlonglong tsid = -1;
    qlonglong onid = -1;
    qlonglong namespaceId = -1;
    qlonglong orbitalPosition = -1;
};

bool parseEnigma2PiconName(const QString& filename, Enigma2PiconReference* reference) {
    static const QRegularExpression pattern(
        QStringLiteral("^1_0_([0-9a-f]+)_([0-9a-f]+)_([0-9a-f]+)_([0-9a-f]+)_([0-9a-f]+)_0_0_0$"),
        QRegularExpression::CaseInsensitiveOption);
    if (!reference) return false;
    const QRegularExpressionMatch match = pattern.match(filename);
    if (!match.hasMatch()) return false;

    bool ok = false;
    reference->serviceType = match.captured(1).toLongLong(&ok, 16);
    if (!ok) return false;
    reference->sid = match.captured(2).toLongLong(&ok, 16);
    if (!ok) return false;
    reference->tsid = match.captured(3).toLongLong(&ok, 16);
    if (!ok) return false;
    reference->onid = match.captured(4).toLongLong(&ok, 16);
    if (!ok) return false;
    reference->namespaceId = match.captured(5).toLongLong(&ok, 16);
    if (!ok) return false;

    reference->orbitalPosition = reference->namespaceId >> 16;
    return reference->orbitalPosition >= 0 && reference->orbitalPosition <= 3600;
}

QString hexIdentifier(qlonglong value) {
    return value < 0 ? QString() : QString::number(value, 16).toLower();
}

qlonglong receiverField(const JObjectPtr& object, const QStringList& keys) {
    if (!object) return -1;
    for (const QString& key : keys) {
        const JValue* value = object->get(key);
        if (!value || value->isNull()) continue;
        const qlonglong number = value->toInt(-1);
        if (number >= 0) return number;
        QString text = value->toString().trimmed();
        if (text.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) text.remove(0, 2);
        bool ok = false;
        const qlonglong hex = text.toLongLong(&ok, 16);
        if (ok && hex >= 0) return hex;
    }
    return -1;
}

qlonglong receiverField(const JObjectPtr& channel, const JObjectPtr& tp,
                        const QStringList& keys) {
    const qlonglong fromChannel = receiverField(channel, keys);
    return fromChannel >= 0 ? fromChannel : receiverField(tp, keys);
}

bool optionalIdentifierMatches(const JObjectPtr& channel, const JObjectPtr& tp,
                               const QStringList& keys, qlonglong expected) {
    const qlonglong actual = receiverField(channel, tp, keys);
    return actual < 0 || actual == expected;
}

QString piconMappingKey(qlonglong orbitalPosition, qlonglong sid, bool radio) {
    return QStringLiteral("%1:%2:%3")
        .arg(orbitalPosition).arg(sid).arg(radio ? QStringLiteral("r") : QStringLiteral("t"));
}

// CHMax / Forever receiver picons use the form:
// <satellite angle decimal>_<transponder frequency decimal>_<SID decimal>_mid.png
// e.g. RTP1 on Hispasat 30.0 W uses 3300_12130_101_mid.png
QString chmaxPiconStem(const JObjectPtr& channel, const ChlDocument* document) {
    if (!channel || !document) return {};
    const JObjectPtr tp = document->tpForChannel(channel);
    if (!tp) return {};
    const JObjectPtr sat = document->satByIndex.value(tp->integer("SatIndex", -1));
    if (!sat) return {};

    const qlonglong sid = receiverField(channel, {QStringLiteral("SID")});
    const qlonglong frequency = receiverField(tp, {QStringLiteral("Freq")});
    const qlonglong orbitalPosition = receiverField(sat, {QStringLiteral("Angle")});
    if (sid < 0 || frequency < 0 || orbitalPosition < 0 || orbitalPosition > 3600) return {};

    return QStringLiteral("%1_%2_%3_mid")
        .arg(QString::number(orbitalPosition), QString::number(frequency),
             QString::number(sid));
}

QString receiverPiconStem(const JObjectPtr& channel, const ChlDocument* document) {
    if (!channel || !document) return {};
    const JObjectPtr tp = document->tpForChannel(channel);
    if (!tp) return {};
    const JObjectPtr sat = document->satByIndex.value(tp->integer("SatIndex", -1));
    if (!sat) return {};

    const qlonglong sid = receiverField(channel, {QStringLiteral("SID")});
    const qlonglong frequency = receiverField(tp, {QStringLiteral("Freq")});
    const qlonglong orbitalPosition = receiverField(sat, {QStringLiteral("Angle")});
    if (sid < 0 || frequency < 0 || orbitalPosition < 0 || orbitalPosition > 3600) return {};

    const QString polarization = tp->string(QStringLiteral("Pol")).trimmed().toUpper();
    QString polarizationCode;
    if (polarization == QStringLiteral("H") || polarization == QStringLiteral("0"))
        polarizationCode = QStringLiteral("0");
    else if (polarization == QStringLiteral("V") || polarization == QStringLiteral("1"))
        polarizationCode = QStringLiteral("1");
    else
        return {};

    // Gosat/Forever/Sunplus/GX channel picons use the receiver DVB form:
    // 0_0_0_<orbital position hex>_<frequency hex>_<pol>_<SID hex>.
    return QStringLiteral("0_0_0_%1_%2_%3_%4")
        .arg(hexIdentifier(orbitalPosition), hexIdentifier(frequency),
             polarizationCode, hexIdentifier(sid));
}

QString enigma2PiconStem(const JObjectPtr& channel, const ChlDocument* document) {
    if (!channel || !document) return {};
    const JObjectPtr tp = document->tpForChannel(channel);
    const JObjectPtr sat = tp ? document->satByIndex.value(tp->integer("SatIndex", -1)) : JObjectPtr();
    const qlonglong sid = receiverField(channel, {QStringLiteral("SID")});
    const qlonglong tsid = receiverField(channel, tp,
        {QStringLiteral("TSID"), QStringLiteral("TID")});
    const qlonglong onid = receiverField(channel, tp,
        {QStringLiteral("ONID"), QStringLiteral("NID")});
    if (sid < 0 || tsid < 0 || onid < 0) return {};

    qlonglong namespaceId = receiverField(channel, tp,
        {QStringLiteral("Namespace"), QStringLiteral("namespace")});
    if (namespaceId < 0) {
        const qlonglong orbitalPosition = receiverField(sat, {QStringLiteral("Angle")});
        if (orbitalPosition < 0 || orbitalPosition > 3600) return {};
        namespaceId = orbitalPosition << 16;
    }

    const QString serviceType = channel->string(QStringLiteral("TVType")) == RADIO
        ? QStringLiteral("2") : QStringLiteral("1");
    return QStringLiteral("1_0_%1_%2_%3_%4_%5_0_0_0")
        .arg(serviceType).arg(hexIdentifier(sid)).arg(hexIdentifier(tsid))
        .arg(hexIdentifier(onid)).arg(hexIdentifier(namespaceId));
}

// Keep the receiver's original JSON type when a value is edited in the generic
// field editor.  In particular the CHMax multistream/T2-MI parameters
// (plsNumber, msTp, msIsid, tsnTp, tsnId, t2miPg, t2miPlpId,
// t2miPayloadPid) are JSON numbers; editing them through a TextField must not
// silently turn them into quoted strings.
JValue coerceEditedValue(const JValue* existing, const QVariant& value) {
    if (existing) {
        switch (existing->type()) {
        case JValue::Type::Number: {
            const QString text = value.toString().trimmed();
            bool ok = false;
            const qlonglong integer = text.toLongLong(&ok);
            if (ok) return JValue::number(integer);
            const double floating = text.toDouble(&ok);
            if (ok) return JValue::number(floating);
            return JValue::number(qlonglong(0));
        }
        case JValue::Type::Bool:
            return JValue::boolValue(value.toBool());
        case JValue::Type::String:
            return JValue::string(value.toString());
        default:
            break;
        }
    }
    if (value.typeId() == QMetaType::Int || value.typeId() == QMetaType::LongLong)
        return JValue::number(value.toLongLong());
    if (value.typeId() == QMetaType::Double) return JValue::number(value.toDouble());
    if (value.typeId() == QMetaType::Bool) return JValue::boolValue(value.toBool());
    return JValue::string(value.toString());
}

constexpr int kTranslationBatchSize = 80;

bool hasArabicScript(const QString& text) {
    for (const QChar ch : text) {
        const ushort u = ch.unicode();
        if ((u >= 0x0600 && u <= 0x06ff) || (u >= 0x0750 && u <= 0x077f)
            || (u >= 0x08a0 && u <= 0x08ff) || (u >= 0xfb50 && u <= 0xfdff)
            || (u >= 0xfe70 && u <= 0xfeff))
            return true;
    }
    return false;
}

bool isTranslatableChannelName(const QString& name) {
    if (name.trimmed().isEmpty() || hasArabicScript(name)) return false;
    for (const QChar ch : name) {
        const ushort u = ch.unicode();
        if ((u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z')) return true;
    }
    return false;
}

QUrl chatEndpoint(const QString& base) {
    QString b = base.trimmed();
    while (b.endsWith('/')) b.chop(1);
    if (b.isEmpty()) return {};
    if (b.endsWith(QStringLiteral("/chat/completions"))) return QUrl(b);
    const QUrl parsed(b);
    if (!parsed.isValid() || parsed.scheme().isEmpty()) return {};
    if (parsed.path().isEmpty() || parsed.path() == QStringLiteral("/"))
        b += QStringLiteral("/v1");
    return QUrl(b + QStringLiteral("/chat/completions"));
}

QByteArray chatRequestBody(const QString& model, const QString& systemPrompt,
                           const QString& userPrompt) {
    const QString body =
        QStringLiteral("{\n  \"model\": ") + jsonEscape(model)
        + QStringLiteral(",\n  \"temperature\": 0,\n  \"messages\": [\n")
        + QStringLiteral("    {\"role\": \"system\", \"content\": ")
        + jsonEscape(systemPrompt) + QStringLiteral("},\n")
        + QStringLiteral("    {\"role\": \"user\", \"content\": ")
        + jsonEscape(userPrompt) + QStringLiteral("}\n  ]\n}");
    return body.toUtf8();
}

QString apiErrorMessage(const QByteArray& body, const QString& fallback) {
    QString parseError;
    const QVector<JObjectPtr> objects = parseJsonStream(QString::fromUtf8(body), &parseError);
    if (parseError.isEmpty() && !objects.isEmpty() && objects.first()) {
        const JValue* error = objects.first()->get(QStringLiteral("error"));
        if (error) {
            QString message;
            if (error->isObject() && error->object())
                message = error->object()->string(QStringLiteral("message"));
            else if (error->isString())
                message = error->toString();
            if (!message.isEmpty()) return message;
        }
    }
    const QString trimmed = QString::fromUtf8(body).trimmed();
    return trimmed.isEmpty() ? fallback : trimmed.left(240);
}

QString chatCompletionContent(const QByteArray& body, QString* error) {
    QString parseError;
    const QVector<JObjectPtr> objects = parseJsonStream(QString::fromUtf8(body), &parseError);
    if (!parseError.isEmpty() || objects.isEmpty() || !objects.first()) {
        if (error) *error = QStringLiteral("The AI service returned invalid JSON.");
        return {};
    }
    const JObjectPtr root = objects.first();
    const JValue* choices = root->get(QStringLiteral("choices"));
    if (!choices || !choices->isArray() || choices->items().isEmpty()) {
        if (error) *error = apiErrorMessage(body, QStringLiteral("The AI response did not contain any choices."));
        return {};
    }
    const JValue& first = choices->items().first();
    if (!first.isObject() || !first.object()) {
        if (error) *error = QStringLiteral("The AI response choice was malformed.");
        return {};
    }
    const JValue* message = first.object()->get(QStringLiteral("message"));
    if (!message || !message->isObject() || !message->object()) {
        if (error) *error = QStringLiteral("The AI response did not contain a message.");
        return {};
    }
    const JValue* content = message->object()->get(QStringLiteral("content"));
    if (!content) {
        if (error) *error = QStringLiteral("The AI response message was empty.");
        return {};
    }
    if (content->isString()) return content->toString();
    if (content->isArray()) {
        QString out;
        for (const JValue& part : content->items()) {
            if (part.isString()) {
                out += part.toString();
            } else if (part.isObject() && part.object()) {
                const QString type = part.object()->string(QStringLiteral("type"));
                if (type.isEmpty() || type == QStringLiteral("text")
                    || type == QStringLiteral("output_text"))
                    out += part.object()->string(QStringLiteral("text"));
            }
        }
        return out;
    }
    if (error) *error = QStringLiteral("The AI response message did not contain text.");
    return {};
}

QString stripMarkdownFence(QString text) {
    text = text.trimmed();
    if (text.startsWith(QStringLiteral("```"))) {
        const int newline = text.indexOf('\n');
        text = newline >= 0 ? text.mid(newline + 1) : text.mid(3);
        text = text.trimmed();
        if (text.endsWith(QStringLiteral("```"))) text.chop(3);
        text = text.trimmed();
    }
    return text;
}

bool parseNameTranslations(const QString& content, int expectedCount,
                           QVector<QString>* translations, QString* error) {
    QString text = stripMarkdownFence(content);
    const int start = text.indexOf('[');
    const int end = text.lastIndexOf(']');
    if (start < 0 || end <= start) {
        if (error) *error = QStringLiteral("The AI reply did not contain a JSON array of translations.");
        return false;
    }
    text = text.mid(start, end - start + 1);
    JValue value;
    QString parseError;
    if (!parseJsonValue(text, &value, &parseError) || !value.isArray()) {
        const QString reason = parseError.isEmpty() ? QStringLiteral("unexpected JSON type") : parseError;
        if (error) *error = QStringLiteral("The AI reply was not a valid JSON array (%1).").arg(reason);
        return false;
    }
    const auto& items = value.items();
    if (items.size() != expectedCount) {
        if (error) *error = QStringLiteral("The AI returned %1 translations for %2 names.")
            .arg(items.size()).arg(expectedCount);
        return false;
    }
    translations->clear();
    translations->reserve(items.size());
    for (const JValue& item : items) {
        if (!item.isString()) {
            if (error) *error = QStringLiteral("The AI reply array contained a non-text value.");
            return false;
        }
        translations->append(item.toString());
    }
    return true;
}

struct AiPresetDef {
    const char* id;
    const char* name;
    const char* baseUrl;
    const char* model;
    const char* keyUrl;
    const char* note;
    bool requiresKey;
    bool freeTier;
};

const QVector<AiPresetDef>& aiPresetDefs() {
    static const QVector<AiPresetDef> presets = {
        // Services with a free tier or recurring free quota. Keep these first.
        {"gemini", "Google Gemini", "https://generativelanguage.googleapis.com/v1beta/openai", "gemini-3.5-flash-lite", "https://aistudio.google.com/apikey", "Free tier via Google AI Studio", true, true},
        {"gemini-hydrogen", "Google Gemini 4 Hydrogen", "https://generativelanguage.googleapis.com/v1beta/openai", "gemini-4-hydrogen", "https://aistudio.google.com/apikey", "Free tier", true, true},
        {"gemini-flash", "Google Gemini 3.8 Flash", "https://generativelanguage.googleapis.com/v1beta/openai", "gemini-3.8-flash", "https://aistudio.google.com/apikey", "Free tier", true, true},
        {"groq", "Groq", "https://api.groq.com/openai/v1", "openai/gpt-oss-120b", "https://console.groq.com/keys", "Free tier with rate limits", true, true},
        {"cerebras", "Cerebras", "https://api.cerebras.ai/v1", "llama-3.3-70b", "https://cloud.cerebras.ai/", "Free tier with rate limits", true, true},
        {"mistral", "Mistral AI", "https://api.mistral.ai/v1", "mistral-small-latest", "https://console.mistral.ai/api-keys", "Free experiment tier", true, true},
        {"openrouter", "OpenRouter", "https://openrouter.ai/api/v1", "meta-llama/llama-3.3-70b-instruct:free", "https://openrouter.ai/keys", "Free :free models with rate limits", true, true},
        {"sambanova", "SambaNova Cloud", "https://api.sambanova.ai/v1", "Meta-Llama-3.3-70B-Instruct", "https://cloud.sambanova.ai/apis", "Free API tier with rate limits", true, true},
        {"nvidia", "NVIDIA NIM", "https://integrate.api.nvidia.com/v1", "meta/llama-3.3-70b-instruct", "https://build.nvidia.com/settings/api-keys", "Free developer credits", true, true},
        {"github", "GitHub Models", "https://models.github.ai/inference", "openai/gpt-4o-mini", "https://github.com/settings/tokens", "Free with GitHub account (PAT needs models:read)", true, true},
        {"cohere", "Cohere", "https://api.cohere.ai/compatibility/v1", "command-a-03-2025", "https://dashboard.cohere.com/api-keys", "Free trial key with rate limits", true, true},
        {"huggingface", "Hugging Face", "https://router.huggingface.co/v1", "meta-llama/Llama-3.3-70B-Instruct", "https://huggingface.co/settings/tokens", "Free monthly inference credits (enable Inference Providers on the token)", true, true},
        {"cloudflare", "Cloudflare Workers AI", "https://api.cloudflare.com/client/v4/accounts/ACCOUNT_ID/ai/v1", "@cf/meta/llama-3.3-70b-instruct-fp8-fast", "https://dash.cloudflare.com/profile/api-tokens", "Free daily quota — replace ACCOUNT_ID in the URL", true, true},
        {"zhipu", "Zhipu GLM", "https://open.bigmodel.cn/api/paas/v4", "glm-4-flash", "https://open.bigmodel.cn/usercenter/apikeys", "GLM-4-Flash is free", true, true},
        {"siliconflow", "SiliconFlow", "https://api.siliconflow.cn/v1", "Qwen/Qwen2.5-7B-Instruct", "https://cloud.siliconflow.cn/account/ak", "Free-tier models available", true, true},
        {"dashscope", "Qwen (DashScope)", "https://dashscope.aliyuncs.com/compatible-mode/v1", "qwen-turbo", "https://bailian.console.aliyun.com/?apiKey=1", "Free quota for new accounts", true, true},
        {"modelscope", "ModelScope", "https://api-inference.modelscope.cn/v1", "Qwen/Qwen2.5-72B-Instruct", "https://modelscope.cn/my/myaccesstoken", "Free daily API-Inference quota", true, true},
        {"together", "Together AI", "https://api.together.xyz/v1", "meta-llama/Llama-3.3-70B-Instruct-Turbo-Free", "https://api.together.ai/settings/api-keys", "Free endpoints available with an API key", true, true},
        {"fireworks", "Fireworks AI", "https://api.fireworks.ai/inference/v1", "accounts/fireworks/models/llama-v3p3-70b-instruct", "https://fireworks.ai/account/api-keys", "Free starter credits", true, true},
        {"nebius", "Nebius AI Studio", "https://api.studio.nebius.com/v1", "meta-llama/Llama-3.3-70B-Instruct", "https://studio.nebius.com/settings/api-keys", "Free starter credits", true, true},
        {"novita", "Novita AI", "https://api.novita.ai/v3/openai", "meta-llama/llama-3.3-70b-instruct", "https://novita.ai/settings/key-management", "Free trial credits", true, true},
        // Paid providers.
        {"openai", "OpenAI", "https://api.openai.com/v1", "gpt-4o-mini", "https://platform.openai.com/api-keys", "Paid API", true, false},
        {"anthropic", "Anthropic Claude", "https://api.anthropic.com/v1", "claude-3-5-haiku-latest", "https://console.anthropic.com/settings/keys", "Paid API", true, false},
        {"xai", "xAI Grok", "https://api.x.ai/v1", "grok-3-mini", "https://console.x.ai/", "Paid API (some free credits)", true, false},
        {"deepseek", "DeepSeek", "https://api.deepseek.com/v1", "deepseek-flash", "https://platform.deepseek.com/api_keys", "Paid API — no free tier on DeepSeek official", true, false},
        // Local servers (free, no API key).
        {"ollama", "Ollama (local)", "http://localhost:11434/v1", "llama3.2", "", "Local server — free, no API key", false, false},
        {"lmstudio", "LM Studio (local)", "http://localhost:1234/v1", "local-model", "", "Local server — free, no API key", false, false},
        {"llamacpp", "llama.cpp server (local)", "http://localhost:8080/v1", "local-model", "", "Local server — free, no API key", false, false},
        {"custom", "Custom", "", "", "", "Any OpenAI-compatible /chat/completions service", false, false},
    };
    return presets;
}

const AiPresetDef* aiPresetById(const QString& presetId) {
    for (const AiPresetDef& p : aiPresetDefs()) {
        if (presetId == QLatin1String(p.id)) return &p;
    }
    return nullptr;
}

QString presetNameForId(const QString& presetId) {
    const AiPresetDef* p = aiPresetById(presetId);
    return p ? QString::fromUtf8(p->name) : QString();
}

QString aiConfigPath() {
    // All app config files live directly under ~/.config/<organization>
    // (for this app: ~/.config/CHMax/ai-agents.json).
    QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    if (dir.isEmpty())
        dir = QDir::homePath() + QStringLiteral("/.config");
    QString org = QCoreApplication::organizationName();
    if (org.isEmpty()) org = QStringLiteral("CHMax");
    const QDir orgDir = QDir(dir).filePath(org);
    return orgDir.filePath(QStringLiteral("ai-agents.json"));
}

bool isValidAiBaseUrl(const QString& baseUrl) {
    const QUrl endpoint = chatEndpoint(baseUrl);
    return endpoint.isValid() && !endpoint.scheme().isEmpty();
}

bool isAiAgentReady(const QmlController::AiAgent& agent) {
    return agent.enabled && isValidAiBaseUrl(agent.baseUrl)
        && !agent.model.trimmed().isEmpty();
}

QString aiAgentLabel(const QmlController::AiAgent& agent) {
    QString name = agent.name.trimmed();
    if (name.isEmpty()) name = presetNameForId(agent.preset);
    if (name.isEmpty()) name = QStringLiteral("AI Agent");
    const QString model = agent.model.trimmed();
    return model.isEmpty() ? name : name + QStringLiteral(" · ") + model;
}

QVariantMap aiAgentToMap(const QmlController::AiAgent& agent, bool includeKey) {
    QVariantMap map;
    map[QStringLiteral("id")] = agent.id;
    map[QStringLiteral("name")] = agent.name;
    map[QStringLiteral("preset")] = agent.preset;
    map[QStringLiteral("baseUrl")] = agent.baseUrl;
    map[QStringLiteral("model")] = agent.model;
    map[QStringLiteral("enabled")] = agent.enabled;
    map[QStringLiteral("hasKey")] = !agent.apiKey.trimmed().isEmpty();
    map[QStringLiteral("label")] = aiAgentLabel(agent);
    const AiPresetDef* preset = aiPresetById(agent.preset);
    map[QStringLiteral("keyUrl")] = preset ? QString::fromUtf8(preset->keyUrl) : QString();
    if (includeKey) map[QStringLiteral("apiKey")] = agent.apiKey;
    return map;
}

QmlController::DocState makeEmptyState() {
    QmlController::DocState state;
    state.doc = ChlDocument::empty();
    state.model = std::make_shared<ChlTableModel>();
    state.undo = std::make_shared<UndoStack>();
    state.mode = EditorMode::Channels;
    state.category = QStringLiteral("all");
    state.model->prepare(state.doc, state.mode);
    state.controller = std::make_shared<DocumentController>(state.doc, state.mode, state.model, state.undo);
    return state;
}

} // namespace

QmlController::QmlController(QObject* parent) : QObject(parent) {
    QSettings s(QStringLiteral("CHMax"), QStringLiteral("CHMaxEditor"));
    m_dark = s.value(QStringLiteral("ui/dark"), true).toBool();
    m_scale = s.value(QStringLiteral("ui/scale"), 1.0).toDouble();
    m_windowX = s.value(QStringLiteral("window/x"), 80).toInt();
    m_windowY = s.value(QStringLiteral("window/y"), 60).toInt();
    m_windowWidth = s.value(QStringLiteral("window/width"), 1680).toInt();
    m_windowHeight = s.value(QStringLiteral("window/height"), 1020).toInt();
    m_windowMaximized = s.value(QStringLiteral("window/maximized"), false).toBool();
    m_sidebarWidth = s.value(QStringLiteral("layout/sidebarWidth"), 320.0).toDouble();
    m_inspectorHeight = s.value(QStringLiteral("layout/inspectorHeight"), 200.0).toDouble();
    m_inspectorWidth = s.value(QStringLiteral("layout/inspectorWidth"), 312.0).toDouble();
    m_summaryHeight = s.value(QStringLiteral("layout/summaryHeight"), 112.0).toDouble();
    m_piconFolder = s.value(QStringLiteral("picons/folder")).toString();
    // An existing folder choice counts as configured (upgrades); a fresh
    // install has no default folder and is asked once on first launch.
    m_piconFolderConfigured = s.value(QStringLiteral("picons/configured"), false).toBool()
        || !m_piconFolder.isEmpty();
    loadAiConfig();
    rebuildPiconIndex();

    m_settingsSaveTimer.setSingleShot(true);
    connect(&m_settingsSaveTimer, &QTimer::timeout, this, [this] { saveSettings(); });

    m_translateRetryTimer.setSingleShot(true);
    connect(&m_translateRetryTimer, &QTimer::timeout, this, [this] { sendTranslationBatch(); });

    newFile();
}

// ntdll!wine_get_version is exported by every Wine build (including the ones
// bundled with Bottles).  Detecting it lets the UI avoid work that Wine cannot
// pace properly, such as the decorative pulse animations.
bool QmlController::underWine() const {
#ifdef Q_OS_WIN
    static const bool wine = []() {
        HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
        return ntdll != nullptr && GetProcAddress(ntdll, "wine_get_version") != nullptr;
    }();
    return wine;
#else
    return false;
#endif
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

QVariantMap QmlController::choosePiconForChannel(int row) {
    QVariantMap result;
    result[QStringLiteral("error")] = QString();
    result[QStringLiteral("selected")] = false;

    const DocState* state = current();
    if (!state || state->mode != EditorMode::Channels || !state->model || !state->doc) {
        result[QStringLiteral("error")] = tr("Channel picons can only be selected in Channels view.");
        return result;
    }
    const JObjectPtr channel = state->model->objectAt(row);
    if (!channel) {
        result[QStringLiteral("error")] = tr("Invalid channel row.");
        return result;
    }
    if (m_piconFolder.isEmpty() || !QDir(m_piconFolder).exists()) {
        result[QStringLiteral("error")] = tr("Choose an available picons folder first.");
        return result;
    }

    const QString stem = chmaxPiconStem(channel, state->doc.get());
    if (stem.isEmpty()) {
        result[QStringLiteral("error")] = tr("This channel has no valid picon name.");
        return result;
    }

    QFileDialog dialog(nullptr, tr("Choose picon for %1").arg(channel->string(QStringLiteral("Name"))));
    dialog.setFileMode(QFileDialog::ExistingFile);
    dialog.setAcceptMode(QFileDialog::AcceptOpen);
    dialog.setDirectory(m_piconFolder);
    dialog.setNameFilters({tr("PNG images (*.png)"), tr("All image files (*.png *.jpg *.jpeg *.bmp *.webp)")});
    const QString selected = dialog.exec() == QDialog::Accepted
        ? dialog.selectedFiles().value(0) : QString();
    if (selected.isEmpty()) return result;

    const QFileInfo sourceInfo(selected);
    if (!sourceInfo.exists() || !sourceInfo.isFile()) {
        result[QStringLiteral("error")] = tr("The selected picon file is not available.");
        return result;
    }

    QImage image;
    if (!image.load(sourceInfo.absoluteFilePath())) {
        result[QStringLiteral("error")] = tr("The selected file is not a readable image.");
        return result;
    }

    const QString target = QDir(m_piconFolder).filePath(stem + QStringLiteral(".png"));
    QSaveFile file(target);
    if (!file.open(QIODevice::WriteOnly)) {
        result[QStringLiteral("error")] = tr("Could not replace the channel picon.");
        return result;
    }
    if (!image.save(&file, "PNG") || !file.commit()) {
        result[QStringLiteral("error")] = tr("Could not save the channel picon as PNG.");
        return result;
    }

    const QStringList others = QDir(m_piconFolder).entryList(
        QStringList{stem + QStringLiteral(".*")}, QDir::Files);
    for (const QString& name : others) {
        const QString path = QDir(m_piconFolder).filePath(name);
        if (path != target) QFile::remove(path);
    }

    rebuildPiconIndex();
    emit piconFolderChanged();
    result[QStringLiteral("selected")] = true;
    result[QStringLiteral("path")] = target;
    return result;
}

QUrl QmlController::piconUrl(int row) const {
    const DocState* state = current();
    if (!state || state->mode != EditorMode::Channels || !state->model || !state->doc)
        return {};
    const JObjectPtr channel = state->model->objectAt(row);
    if (!channel) return {};

    const QStringList stems{chmaxPiconStem(channel, state->doc.get()),
                            receiverPiconStem(channel, state->doc.get()),
                            enigma2PiconStem(channel, state->doc.get())};
    for (const QString& stem : stems) {
        if (stem.isEmpty()) continue;
        const QString path = m_piconFiles.value(stem.toCaseFolded());
        if (!path.isEmpty()) return QUrl::fromLocalFile(path);
    }
    return {};
}

void QmlController::rebuildPiconIndex() {
    m_piconFiles.clear();
    const QDir root(m_piconFolder);
    if (m_piconFolder.isEmpty() || !root.exists()) return;

    QDirIterator files(root.absolutePath(), QDir::Files | QDir::NoDotAndDotDot,
                       QDirIterator::Subdirectories);
    while (files.hasNext()) {
        const QFileInfo info(files.next());
        if (!isPiconImageFile(info)) continue;
        const QString suffix = info.suffix();
        const QString key = (suffix.isEmpty() ? info.fileName() : info.completeBaseName()).toCaseFolded();
        if (!key.isEmpty() && !m_piconFiles.contains(key))
            m_piconFiles.insert(key, info.absoluteFilePath());
    }
}

void QmlController::ensurePiconFolderChosenOnFirstRun() {
    if (m_piconFolderConfigured) return;
    // Never block the CI/headless smoke test on a modal dialog.
    if (QCoreApplication::arguments().contains(QStringLiteral("--smoke-test"))) return;

    // Remember that first-run setup was offered (even if cancelled) so the
    // user is only asked once; the choice itself is persisted by
    // choosePiconFolder()/saveSettings() and reused on later launches.
    m_piconFolderConfigured = true;
    saveSettings();
    if (!m_piconFolder.isEmpty() && QDir(m_piconFolder).exists()) return;
    choosePiconFolder();
}

void QmlController::choosePiconFolder() {
    const QString start = !m_piconFolder.isEmpty() && QDir(m_piconFolder).exists()
        ? m_piconFolder : QDir::homePath();
    QFileDialog dialog(nullptr, QObject::tr("Choose picons folder"));
    dialog.setFileMode(QFileDialog::Directory);
    dialog.setAcceptMode(QFileDialog::AcceptOpen);
    dialog.setOption(QFileDialog::ShowDirsOnly, true);
    dialog.setDirectory(start);
    const QString selected = dialog.exec() == QDialog::Accepted
        ? dialog.selectedFiles().value(0) : QString();
    if (selected.isEmpty()) return;

    m_piconFolderConfigured = true;
    const QString normalized = QDir::cleanPath(QFileInfo(selected).absoluteFilePath());
    if (normalized == m_piconFolder) { saveSettings(); return; }
    m_piconFolder = normalized;
    rebuildPiconIndex();
    saveSettings();
    emit piconFolderChanged();
}

void QmlController::clearPiconFolder() {
    if (m_piconFolder.isEmpty()) return;
    m_piconFolder.clear();
    m_piconFiles.clear();
    saveSettings();
    emit piconFolderChanged();
}

QVariantMap QmlController::convertEnigma2Picons() {
    QVariantMap result;
    result[QStringLiteral("candidateFiles")] = 0;
    result[QStringLiteral("created")] = 0;
    result[QStringLiteral("ambiguous")] = 0;
    result[QStringLiteral("unmatched")] = 0;
    result[QStringLiteral("alreadyExists")] = 0;
    result[QStringLiteral("failed")] = 0;
    result[QStringLiteral("error")] = QString();
    const DocState* state = current();
    if (!state || !state->doc || state->doc->channels.isEmpty()) {
        result[QStringLiteral("error")] = tr("Load a channel list before converting picons.");
        return result;
    }

    const QDir root(m_piconFolder);
    if (m_piconFolder.isEmpty() || !root.exists()) {
        result[QStringLiteral("error")] = tr("Choose an available picons folder first.");
        return result;
    }

    QVector<QFileInfo> imageFiles;
    QHash<QString, QSet<QString>> existingStems;
    QDirIterator files(root.absolutePath(), QDir::Files | QDir::NoDotAndDotDot,
                       QDirIterator::Subdirectories);
    while (files.hasNext()) {
        const QFileInfo info(files.next());
        if (!isPiconImageFile(info)) continue;
        imageFiles.append(info);
        const QString directoryKey = QDir::cleanPath(info.absolutePath()).toCaseFolded();
        existingStems[directoryKey].insert(info.completeBaseName().toCaseFolded());
    }

    QHash<QString, QVector<JObjectPtr>> channelsBySatelliteSid;
    for (const JObjectPtr& channel : state->doc->channels) {
        const qlonglong sid = receiverField(channel, {QStringLiteral("SID")});
        const JObjectPtr tp = state->doc->tpForChannel(channel);
        const JObjectPtr sat = tp ? state->doc->satByIndex.value(tp->integer(QStringLiteral("SatIndex"), -1)) : JObjectPtr();
        const qlonglong orbitalPosition = receiverField(sat, {QStringLiteral("Angle")});
        if (sid < 0 || orbitalPosition < 0 || orbitalPosition > 3600) continue;
        const bool radio = channel->string(QStringLiteral("TVType")) == RADIO;
        channelsBySatelliteSid[piconMappingKey(orbitalPosition, sid, radio)].append(channel);
    }

    int candidateFiles = 0;
    int created = 0;
    int ambiguous = 0;
    int unmatched = 0;
    int alreadyExists = 0;
    int failed = 0;
    for (const QFileInfo& info : imageFiles) {
        Enigma2PiconReference reference;
        if (!parseEnigma2PiconName(info.completeBaseName(), &reference)) continue;
        ++candidateFiles;

        const bool referenceIsRadio = reference.serviceType == 2 || reference.serviceType == 10;
        const QVector<JObjectPtr> possibleMatches = channelsBySatelliteSid.value(
            piconMappingKey(reference.orbitalPosition, reference.sid, referenceIsRadio));
        QVector<JObjectPtr> matches;
        for (const JObjectPtr& channel : possibleMatches) {
            const JObjectPtr tp = state->doc->tpForChannel(channel);
            if (!tp) continue;
            const JObjectPtr sat = state->doc->satByIndex.value(tp->integer(QStringLiteral("SatIndex"), -1));
            if (receiverField(sat, {QStringLiteral("Angle")}) != reference.orbitalPosition) continue;
            if (!optionalIdentifierMatches(channel, tp,
                    {QStringLiteral("TSID"), QStringLiteral("TID")}, reference.tsid)) continue;
            if (!optionalIdentifierMatches(channel, tp,
                    {QStringLiteral("ONID"), QStringLiteral("NID")}, reference.onid)) continue;
            matches.append(channel);
        }

        if (matches.isEmpty()) {
            ++unmatched;
            continue;
        }
        if (matches.size() != 1) {
            ++ambiguous;
            continue;
        }

        const QString stem = chmaxPiconStem(matches.first(), state->doc.get());
        if (stem.isEmpty()) {
            ++failed;
            continue;
        }
        const QString directoryKey = QDir::cleanPath(info.absolutePath()).toCaseFolded();
        const QString stemKey = stem.toCaseFolded();
        if (existingStems[directoryKey].contains(stemKey)) {
            ++alreadyExists;
            continue;
        }

        const QString suffix = info.suffix();
        const QString targetName = suffix.isEmpty() ? stem : stem + QLatin1Char('.') + suffix;
        const QString targetPath = QDir(info.absolutePath()).filePath(targetName);
        if (QFileInfo::exists(targetPath) || !QFile::copy(info.absoluteFilePath(), targetPath)) {
            ++failed;
            continue;
        }
        existingStems[directoryKey].insert(stemKey);
        ++created;
    }

    result[QStringLiteral("candidateFiles")] = candidateFiles;
    result[QStringLiteral("created")] = created;
    result[QStringLiteral("ambiguous")] = ambiguous;
    result[QStringLiteral("unmatched")] = unmatched;
    result[QStringLiteral("alreadyExists")] = alreadyExists;
    result[QStringLiteral("failed")] = failed;
    if (created > 0) {
        rebuildPiconIndex();
        emit piconFolderChanged();
    }
    return result;
}

void QmlController::startLyngsatDownload(bool includeTv, bool includeRadio,
                                         bool overwriteExisting,
                                         const QVariantList& satelliteIndices) {
    QVariantMap immediate;
    immediate[QStringLiteral("error")] = QString();
    immediate[QStringLiteral("cancelled")] = false;
    immediate[QStringLiteral("candidates")] = 0;
    immediate[QStringLiteral("matched")] = 0;
    immediate[QStringLiteral("created")] = 0;
    immediate[QStringLiteral("alreadyExists")] = 0;
    immediate[QStringLiteral("noMatch")] = 0;
    immediate[QStringLiteral("downloadFailed")] = 0;
    immediate[QStringLiteral("pageFailures")] = 0;

    if (m_lyngsatRunning) {
        immediate[QStringLiteral("error")] = tr("A LyngSat picon download is already running.");
        emit lyngsatFinished(immediate);
        return;
    }
    const DocState* state = current();
    if (!state || !state->doc || state->doc->channels.isEmpty()) {
        immediate[QStringLiteral("error")] = tr("Load a channel list before downloading picons.");
        emit lyngsatFinished(immediate);
        return;
    }
    if (m_piconFolder.isEmpty() || !QDir(m_piconFolder).exists()) {
        immediate[QStringLiteral("error")] = tr("Choose an available picons folder first.");
        emit lyngsatFinished(immediate);
        return;
    }
    if (!includeTv && !includeRadio) {
        immediate[QStringLiteral("error")] = tr("Select TV channels, radio channels, or both.");
        emit lyngsatFinished(immediate);
        return;
    }

    if (!m_network) m_network = new QNetworkAccessManager(this);

    m_lyngsatRunning = true;
    m_lyngsatCancelled = false;
    m_lyngsatOverwrite = overwriteExisting;
    m_lyngsatResult = immediate;
    m_lyngsatDoc = state->doc;
    m_lyngsatPages.clear();
    m_lyngsatItems.clear();
    m_lyngsatScheduledStems.clear();
    m_lyngsatLogoCache.clear();
    m_lyngsatPageIndex = 0;
    m_lyngsatItemIndex = 0;
    m_lyngsatCandidates = 0;
    m_lyngsatMatched = 0;
    m_lyngsatCreated = 0;
    m_lyngsatAlreadyExists = 0;
    m_lyngsatNoMatch = 0;
    m_lyngsatDownloadFailed = 0;
    m_lyngsatPageFailures = 0;

    QSet<qlonglong> selectedSatIndexes;
    for (const QVariant& value : satelliteIndices) {
        bool ok = false;
        const qlonglong index = value.toLongLong(&ok);
        if (ok) selectedSatIndexes.insert(index);
    }
    const bool filterBySatellite = !satelliteIndices.isEmpty();

    // Group the document's channels by first letter/digit and TV/radio.  The
    // numeric index pages (1.html .. 9.html) are always included for the
    // selected channel types because LyngSat keeps digit-led names there.
    QHash<QString, LyngsatPageTask> pageMap;
    auto ensurePage = [&](bool radio, const QString& pageKey) -> LyngsatPageTask& {
        const QString key = QStringLiteral("%1:%2")
            .arg(radio ? QStringLiteral("r") : QStringLiteral("t")).arg(pageKey);
        LyngsatPageTask& task = pageMap[key];
        if (task.url.isEmpty()) {
            task.radio = radio;
            task.url = QStringLiteral("https://www.lyngsat.com/logo/%1/%2.html")
                .arg(radio ? QStringLiteral("radiochannel") : QStringLiteral("tvchannel"))
                .arg(pageKey);
        }
        return task;
    };
    if (includeTv) {
        for (int digit = 1; digit <= 9; ++digit)
            ensurePage(false, QString::number(digit));
    }
    if (includeRadio) {
        for (int digit = 1; digit <= 9; ++digit)
            ensurePage(true, QString::number(digit));
    }

    for (const JObjectPtr& channel : state->doc->channels) {
        if (!channel) continue;
        const bool radio = channel->string(QStringLiteral("TVType")) == RADIO;
        if (radio ? !includeRadio : !includeTv) continue;
        if (filterBySatellite) {
            const JObjectPtr tp = state->doc->tpForChannel(channel);
            if (!tp || !selectedSatIndexes.contains(tp->integer(QStringLiteral("SatIndex"), -1)))
                continue;
        }
        const QString name = channel->string(QStringLiteral("Name")).trimmed();
        if (name.isEmpty()) continue;
        ++m_lyngsatCandidates;

        QChar first;
        for (const QChar c : name) {
            if (c.isLetterOrNumber()) { first = c.toUpper(); break; }
        }
        if (first.isNull() || first.unicode() > 0x7f) {
            ++m_lyngsatNoMatch;
            continue;
        }
        QString pageKey;
        const ushort code = first.unicode();
        if (code >= '1' && code <= '9') {
            pageKey = QString(first);
        } else if (code >= 'A' && code <= 'Z') {
            pageKey = QString(first);
        } else {
            // LyngSat has no 0.html entries and no non-ASCII index pages.
            ++m_lyngsatNoMatch;
            continue;
        }
        ensurePage(radio, pageKey).channels.append(channel);
    }

    bool hasMappedChannels = false;
    for (auto it = pageMap.constBegin(); it != pageMap.constEnd(); ++it) {
        if (!it.value().channels.isEmpty()) {
            hasMappedChannels = true;
            break;
        }
    }
    for (auto it = pageMap.constBegin(); it != pageMap.constEnd(); ++it)
        m_lyngsatPages.append(it.value());
    std::sort(m_lyngsatPages.begin(), m_lyngsatPages.end(),
              [](const LyngsatPageTask& a, const LyngsatPageTask& b) {
                  if (a.radio != b.radio) return !a.radio;
                  return a.url < b.url;
              });
    m_lyngsatResult[QStringLiteral("candidates")] = m_lyngsatCandidates;

    if (m_lyngsatCandidates == 0 || !hasMappedChannels) {
        immediate[QStringLiteral("error")] = m_lyngsatCandidates == 0
            ? tr("No TV or radio channels match the selected filters.")
            : tr("No TV or radio channel names could be mapped to a LyngSat index page.");
        immediate[QStringLiteral("candidates")] = m_lyngsatCandidates;
        immediate[QStringLiteral("noMatch")] = m_lyngsatNoMatch;
        m_lyngsatRunning = false;
        m_lyngsatDoc.reset();
        emit lyngsatFinished(immediate);
        return;
    }

    emit lyngsatProgress(0, m_lyngsatPages.size(), tr("Scanning LyngSat pages…"));
    lyngsatFetchNextPage();
}

void QmlController::cancelLyngsatDownload() {
    if (!m_lyngsatRunning) return;
    m_lyngsatCancelled = true;
    lyngsatFinish();
}

void QmlController::lyngsatFetchNextPage() {
    if (!m_lyngsatRunning) return;
    if (m_lyngsatCancelled) { lyngsatFinish(); return; }
    if (m_lyngsatPageIndex >= m_lyngsatPages.size()) {
        if (m_lyngsatItems.isEmpty()) { lyngsatFinish(); return; }
        m_lyngsatItemIndex = 0;
        emit lyngsatProgress(0, m_lyngsatItems.size(), tr("Downloading picons…"));
        lyngsatStartNextLogo();
        return;
    }

    emit lyngsatProgress(m_lyngsatPageIndex, m_lyngsatPages.size(),
        tr("Scanning LyngSat page %1 of %2…")
            .arg(m_lyngsatPageIndex + 1).arg(m_lyngsatPages.size()));

    QNetworkRequest request(QUrl(m_lyngsatPages[m_lyngsatPageIndex].url));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(30000);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("Mozilla/5.0 (X11; Linux x86_64) CHMaxEditor/1.0"));
    request.setRawHeader("Accept", "text/html,application/xhtml+xml,*/*;q=0.8");
    QNetworkReply* reply = m_network->get(request);
    m_lyngsatReply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        lyngsatOnPageFinished(reply);
    });
}

void QmlController::lyngsatOnPageFinished(QNetworkReply* reply) {
    if (!reply) return;
    reply->deleteLater();
    if (m_lyngsatReply == reply) m_lyngsatReply = nullptr;
    if (!m_lyngsatRunning) return;
    if (m_lyngsatCancelled) { lyngsatFinish(); return; }

    const LyngsatPageTask task = m_lyngsatPages.value(m_lyngsatPageIndex);
    if (reply->error() != QNetworkReply::NoError) {
        ++m_lyngsatPageFailures;
    } else {
        const QVector<LyngsatLogoEntry> entries = parseLyngsatLogoPage(reply->readAll());
        if (m_lyngsatDoc && !entries.isEmpty()) {
            for (const JObjectPtr& channel : task.channels) {
                if (!channel) continue;
                const QString stem = chmaxPiconStem(channel, m_lyngsatDoc.get());
                if (stem.isEmpty()) { ++m_lyngsatNoMatch; continue; }
                const QString stemKey = stem.toCaseFolded();
                if (m_lyngsatScheduledStems.contains(stemKey)) continue;
                if (!m_lyngsatOverwrite && lyngsatPiconExists(stem)) {
                    ++m_lyngsatAlreadyExists;
                    continue;
                }
                const LyngsatLogoEntry* entry = findLyngsatEntry(
                    entries, channel->string(QStringLiteral("Name")));
                if (!entry) { ++m_lyngsatNoMatch; continue; }

                LyngsatDownloadItem item;
                item.stem = stem;
                item.logoUrl = absoluteLyngsatUrl(entry->logoPath);
                m_lyngsatItems.append(item);
                m_lyngsatScheduledStems.insert(stemKey);
                ++m_lyngsatMatched;
            }
        }
    }

    ++m_lyngsatPageIndex;
    lyngsatFetchNextPage();
}

void QmlController::lyngsatStartNextLogo() {
    if (!m_lyngsatRunning) return;
    if (m_lyngsatCancelled) { lyngsatFinish(); return; }
    if (m_lyngsatItemIndex >= m_lyngsatItems.size()) { lyngsatFinish(); return; }

    const LyngsatDownloadItem item = m_lyngsatItems[m_lyngsatItemIndex];
    emit lyngsatProgress(m_lyngsatItemIndex, m_lyngsatItems.size(),
        tr("Downloading picon %1 of %2…")
            .arg(m_lyngsatItemIndex + 1).arg(m_lyngsatItems.size()));

    if (m_lyngsatLogoCache.contains(item.logoUrl)) {
        lyngsatSaveLogo(item, m_lyngsatLogoCache.value(item.logoUrl));
        ++m_lyngsatItemIndex;
        QTimer::singleShot(0, this, [this] { lyngsatStartNextLogo(); });
        return;
    }

    QNetworkRequest request(QUrl(item.logoUrl));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(30000);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("Mozilla/5.0 (X11; Linux x86_64) CHMaxEditor/1.0"));
    // LyngSat serves a placeholder image for hotlinked logos unless the
    // request looks like it comes from its own pages.
    request.setRawHeader("Referer", "https://www.lyngsat.com/");
    // LyngSat rasterises SVG logos when the client does not request SVG.
    request.setRawHeader("Accept", "image/png,image/jpeg,image/webp,image/*;q=0.9,*/*;q=0.5");
    QNetworkReply* reply = m_network->get(request);
    m_lyngsatReply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        lyngsatOnLogoFinished(reply);
    });
}

void QmlController::lyngsatOnLogoFinished(QNetworkReply* reply) {
    if (!reply) return;
    reply->deleteLater();
    if (m_lyngsatReply == reply) m_lyngsatReply = nullptr;
    if (!m_lyngsatRunning) return;
    if (m_lyngsatCancelled) { lyngsatFinish(); return; }

    if (m_lyngsatItemIndex < m_lyngsatItems.size()) {
        const LyngsatDownloadItem item = m_lyngsatItems[m_lyngsatItemIndex];
        if (reply->error() == QNetworkReply::NoError) {
            const QByteArray bytes = reply->readAll();
            if (!bytes.isEmpty() && qint64(bytes.size()) <= 8 * 1024 * 1024) {
                m_lyngsatLogoCache.insert(item.logoUrl, bytes);
                lyngsatSaveLogo(item, bytes);
            } else {
                ++m_lyngsatDownloadFailed;
            }
        } else {
            ++m_lyngsatDownloadFailed;
        }
    }

    ++m_lyngsatItemIndex;
    lyngsatStartNextLogo();
}

void QmlController::lyngsatSaveLogo(const LyngsatDownloadItem& item,
                                    const QByteArray& bytes) {
    const QDir dir(m_piconFolder);
    if (!dir.exists()) { ++m_lyngsatDownloadFailed; return; }

    const QString target = dir.filePath(item.stem + QStringLiteral(".png"));
    if (!m_lyngsatOverwrite && QFileInfo::exists(target)) {
        ++m_lyngsatAlreadyExists;
        return;
    }

    // LyngSat already serves PNG data for most logos (including SVG URLs), so
    // keep the payload untouched when possible and convert other formats.
    static const QByteArray pngMagic = QByteArrayLiteral("\x89PNG\r\n\x1a\n");
    QByteArray payload = bytes;
    if (!payload.startsWith(pngMagic)) {
        QImage image;
        if (!image.loadFromData(bytes)) { ++m_lyngsatDownloadFailed; return; }
        QBuffer buffer(&payload);
        if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG")) {
            ++m_lyngsatDownloadFailed;
            return;
        }
    }

    // QSaveFile writes to a temporary file and only replaces the target on
    // commit, so a failed download can never destroy an existing picon.
    QSaveFile file(target);
    if (!file.open(QIODevice::WriteOnly) || file.write(payload) != payload.size()
        || !file.commit()) {
        ++m_lyngsatDownloadFailed;
        return;
    }

    if (m_lyngsatOverwrite) {
        const QStringList others = dir.entryList(
            QStringList{item.stem + QStringLiteral(".*")}, QDir::Files);
        for (const QString& name : others) {
            const QString path = dir.filePath(name);
            if (path != target) QFile::remove(path);
        }
    }
    ++m_lyngsatCreated;
}

bool QmlController::lyngsatPiconExists(const QString& stem) const {
    if (m_piconFolder.isEmpty()) return false;
    const QDir dir(m_piconFolder);
    return !dir.entryList(QStringList{stem + QStringLiteral(".*")}, QDir::Files).isEmpty();
}

void QmlController::lyngsatFinish(const QString& error) {
    if (!m_lyngsatRunning) return;
    m_lyngsatRunning = false;
    if (m_lyngsatReply) {
        QNetworkReply* reply = m_lyngsatReply;
        m_lyngsatReply = nullptr;
        reply->abort();
    }

    m_lyngsatResult[QStringLiteral("error")] = error;
    m_lyngsatResult[QStringLiteral("cancelled")] = m_lyngsatCancelled;
    m_lyngsatResult[QStringLiteral("candidates")] = m_lyngsatCandidates;
    m_lyngsatResult[QStringLiteral("matched")] = m_lyngsatMatched;
    m_lyngsatResult[QStringLiteral("created")] = m_lyngsatCreated;
    m_lyngsatResult[QStringLiteral("alreadyExists")] = m_lyngsatAlreadyExists;
    m_lyngsatResult[QStringLiteral("noMatch")] = m_lyngsatNoMatch;
    m_lyngsatResult[QStringLiteral("downloadFailed")] = m_lyngsatDownloadFailed;
    m_lyngsatResult[QStringLiteral("pageFailures")] = m_lyngsatPageFailures;
    if (m_lyngsatCreated > 0) {
        rebuildPiconIndex();
        emit piconFolderChanged();
    }
    emit lyngsatFinished(m_lyngsatResult);
    m_lyngsatPages.clear();
    m_lyngsatItems.clear();
    m_lyngsatScheduledStems.clear();
    m_lyngsatLogoCache.clear();
    m_lyngsatDoc.reset();
}

int QmlController::mode() const { auto* c = current(); return c ? static_cast<int>(c->mode) : 0; }
QString QmlController::category() const { auto* c = current(); return c ? c->category : QStringLiteral("all"); }
int QmlController::totalCount() const {
    auto* c = current();
    if (!c || !c->doc) return 0;
    if (c->mode == EditorMode::Transponders) return c->doc->tps.size();
    if (c->mode == EditorMode::Favourites) {
        return c->controller ? c->controller->objectsForCategory().size()
                             : c->doc->channels.size();
    }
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
    // Opening a file into the untouched startup tab keeps the UI in the clean
    // single-document view instead of leaving an empty "Untitled" tab behind.
    if (currentTabPristine()) {
        m_tabs[m_activeTab] = std::move(state);
    } else {
        m_tabs.append(std::move(state));
        m_activeTab = m_tabs.size() - 1;
    }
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

bool QmlController::currentTabPristine() const {
    auto* c = current();
    if (!c || !c->doc || !c->undo) return false;
    return c->doc->path.isEmpty() && c->doc->channels.isEmpty()
        && c->doc->tps.isEmpty() && c->doc->favs.isEmpty() && c->doc->sats.isEmpty()
        && !c->undo->canUndo() && !c->undo->canRedo();
}

void QmlController::newFile() {
    if (currentTabPristine()) return;
    m_tabs.append(makeEmptyState());
    m_activeTab = m_tabs.size() - 1;
    connectCurrent();
    rebuild();
    emit filePathChanged();
    emit tabsChanged();
}

void QmlController::closeTab(int index) {
    if (index < 0) index = m_activeTab;
    if (index < 0 || index >= m_tabs.size()) return;
    if (m_tabs.size() == 1) {
        m_tabs[0] = makeEmptyState();
        m_activeTab = 0;
        connectCurrent();
        rebuild();
        emit filePathChanged();
        emit tabsChanged();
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

void QmlController::saveSettings() const {
    QSettings s(QStringLiteral("CHMax"), QStringLiteral("CHMaxEditor"));
    s.setValue(QStringLiteral("ui/dark"), m_dark);
    s.setValue(QStringLiteral("ui/scale"), m_scale);
    s.setValue(QStringLiteral("window/x"), m_windowX);
    s.setValue(QStringLiteral("window/y"), m_windowY);
    s.setValue(QStringLiteral("window/width"), m_windowWidth);
    s.setValue(QStringLiteral("window/height"), m_windowHeight);
    s.setValue(QStringLiteral("window/maximized"), m_windowMaximized);
    s.setValue(QStringLiteral("layout/sidebarWidth"), m_sidebarWidth);
    s.setValue(QStringLiteral("layout/inspectorHeight"), m_inspectorHeight);
    s.setValue(QStringLiteral("layout/inspectorWidth"), m_inspectorWidth);
    s.setValue(QStringLiteral("layout/summaryHeight"), m_summaryHeight);
    s.setValue(QStringLiteral("picons/folder"), m_piconFolder);
    s.setValue(QStringLiteral("picons/configured"), m_piconFolderConfigured);
    // AI agents and API keys are stored in the AI agents JSON file instead.
    s.remove(QStringLiteral("ai/baseUrl"));
    s.remove(QStringLiteral("ai/model"));
    s.remove(QStringLiteral("ai/apiKey"));
}

void QmlController::setDark(bool dark) {
    if (dark == m_dark) return;
    m_dark = dark;
    for (auto& t : m_tabs) if (t.model) t.model->dark = dark;
    saveSettings();
    emit darkChanged();
}

void QmlController::setUiScale(double scale) {
    const double clamped = qBound(0.6, scale, 3.0);
    if (qFuzzyCompare(clamped + 1.0, m_scale + 1.0)) return;
    m_scale = clamped;
    emit uiScaleChanged();
    m_settingsSaveTimer.start(400);
}

void QmlController::saveWindowGeometry(int x, int y, int width, int height, bool maximized) {
    const bool changed = (m_windowX != x || m_windowY != y || m_windowWidth != width
                          || m_windowHeight != height || m_windowMaximized != maximized);
    m_windowX = x; m_windowY = y; m_windowWidth = width; m_windowHeight = height; m_windowMaximized = maximized;
    if (changed) { saveSettings(); emit windowGeometryChanged(); }
}

void QmlController::setSidebarWidth(double width) {
    const double clamped = qBound(220.0, width, 560.0);
    if (qFuzzyCompare(m_sidebarWidth + 1.0, clamped + 1.0)) return;
    m_sidebarWidth = clamped;
    emit layoutChanged();
    m_settingsSaveTimer.start(400);
}

void QmlController::setInspectorHeight(double height) {
    const double clamped = qBound(120.0, height, 520.0);
    if (qFuzzyCompare(m_inspectorHeight + 1.0, clamped + 1.0)) return;
    m_inspectorHeight = clamped;
    emit layoutChanged();
    m_settingsSaveTimer.start(400);
}

void QmlController::setInspectorWidth(double width) {
    const double clamped = qBound(240.0, width, 520.0);
    if (qFuzzyCompare(m_inspectorWidth + 1.0, clamped + 1.0)) return;
    m_inspectorWidth = clamped;
    emit layoutChanged();
    m_settingsSaveTimer.start(400);
}

void QmlController::setSummaryHeight(double height) {
    const double clamped = qBound(70.0, height, 260.0);
    if (qFuzzyCompare(m_summaryHeight + 1.0, clamped + 1.0)) return;
    m_summaryHeight = clamped;
    emit layoutChanged();
    m_settingsSaveTimer.start(400);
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

    const QHash<QString, int> counts = c->controller
        ? c->controller->categoryCounts()
        : QHash<QString, int>();

    QVariantMap m;
    if (c->mode == EditorMode::Transponders) {
        m["key"] = QStringLiteral("tps");
        m["label"] = QStringLiteral("All transponders");
        m["count"] = QVariant::fromValue(c->doc->tps.size());
        out.append(m);
    } else if (c->mode == EditorMode::Favourites) {
        m["key"] = QStringLiteral("favall");
        m["label"] = QStringLiteral("All favourite channels");
        m["count"] = QVariant::fromValue(counts.value("favall"));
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
        m["count"] = QVariant::fromValue(counts.value("favall"));
        out.append(m);
        // Satellites - count channels per satellite using correct field name "Index"
        QHash<int, int> chPerSat;
        for (const auto& ch : c->doc->channels) {
            auto tp = c->doc->tpForChannel(ch);
            if (tp) chPerSat[tp->integer("SatIndex", -1)] += 1;
        }
        for (const auto& sat : c->doc->sats) {
            const int idx = sat->integer("Index");  // CHL format uses capital "Index"
            const QString name = sat->string("Name");
            const QString angle = formatSatAngle(sat->get("Angle"));
            m.clear();
            m["key"] = QStringLiteral("sat:%1").arg(idx);
            m["label"] = angle.isEmpty() || angle == QStringLiteral("—") ? name
                         : QStringLiteral("%1 (%2)").arg(name).arg(angle);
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
            const qlonglong satIdx = sat->integer("Index", -1);
            QString satName = sat->string("Name");
            if (satName.isEmpty()) satName = QStringLiteral("Sat %1").arg(satIdx);
            const QString angle = formatSatAngle(sat->get("Angle"));
            m.clear();
            m["key"] = QStringLiteral("tpsat:%1").arg(satIdx);
            m["label"] = angle.isEmpty() || angle == QStringLiteral("—") ? satName
                         : QStringLiteral("%1 (%2)").arg(satName).arg(angle);
            m["count"] = QVariant::fromValue(tpCounts.value(satIdx, 0));
            out.append(m);
        }
    } else {
        // Favourites mode
        m.clear();
        m["key"] = QStringLiteral("favall");
        m["label"] = QStringLiteral("All favourites");
        m["count"] = QVariant::fromValue(counts.value("favall"));
        out.append(m);
        // Individual favourites
        for (const auto& fav : c->doc->favs) {
            int idx = fav->integer("Index");
            m.clear();
            m["key"] = QStringLiteral("fav:%1").arg(idx);
            m["label"] = fav->string("Name");
            m["count"] = QVariant::fromValue(counts.value(QStringLiteral("fav:%1").arg(idx)));
            out.append(m);
        }
    }

    return out;
}

QVariantMap QmlController::stats() {
    QVariantMap out;
    auto* c = current();
    if (!c || !c->doc) return out;

    int t2miChannels = 0;
    int encryptedChannels = 0;
    QSet<qlonglong> t2miTps;
    QSet<qlonglong> msTps;
    for (const JObjectPtr& channel : c->doc->channels) {
        const qlonglong pg = channel->integer("t2miPg", 0);
        const qlonglong plp = channel->integer("t2miPlpId", 0);
        if (pg || plp) {
            ++t2miChannels;
            t2miTps.insert(channel->integer("TPIndex", -1));
        }
        const QString ca = channel->string("CA").trimmed();
        if (!ca.isEmpty() && ca != QStringLiteral("0")
                && ca.compare(QStringLiteral("none"), Qt::CaseInsensitive) != 0)
            ++encryptedChannels;
        if (const JObjectPtr tp = c->doc->tpForChannel(channel)) {
            qlonglong pls = DEFAULT_PLS;
            if (const JValue* value = tp->get("plsNumber"))
                pls = value->isNull() ? 0 : value->toInt(0);
            const bool hasMs = tp->integer("msTp", 0) || tp->integer("msIsid", 0)
                    || tp->integer("tsnTp", 0) || tp->integer("tsnId", 0);
            if (pls != DEFAULT_PLS || hasMs)
                msTps.insert(tp->integer("Index", -1));
        }
    }

    out["channels"] = c->doc->channels.size();
    out["transponders"] = c->doc->tps.size();
    out["favourites"] = c->doc->favs.size();
    out["satellites"] = c->doc->sats.size();

    int piconCount = 0;
    if (!m_piconFolder.isEmpty()) {
        const QDir root(m_piconFolder);
        if (root.exists()) {
            QDirIterator piconFiles(root.absolutePath(), QDir::Files | QDir::NoDotAndDotDot,
                                    QDirIterator::Subdirectories);
            while (piconFiles.hasNext()) {
                const QFileInfo info(piconFiles.next());
                if (isPiconImageFile(info)) ++piconCount;
            }
        }
    }
    out["picons"] = piconCount;

    out["t2miChannels"] = t2miChannels;
    out["t2miTransponders"] = t2miTps.size();
    out["multistreamTransponders"] = msTps.size();
    out["encryptedChannels"] = encryptedChannels;
    const QFileInfo info(c->doc->path);
    out["fileSize"] = info.exists() ? static_cast<qlonglong>(info.size()) : 0;
    out["hasFile"] = !c->doc->path.isEmpty();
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

QVariantMap QmlController::transponderDetails(int index) {
    QVariantMap out;
    auto* c = current();
    if (!c || !c->doc) return out;
    const JObjectPtr tp = c->doc->tpByIndex.value(index);
    if (!tp) return out;
    for (const auto& f : tp->fields) {
        if (f.second.isString()) out[f.first] = f.second.toString();
        else if (f.second.isNumber()) out[f.first] = f.second.toInt();
        else if (f.second.isBool()) out[f.first] = f.second.toBool();
    }
    return out;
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
        const QString name = sat->string("Name");
        const QString angle = formatSatAngle(sat->get("Angle"));
        m["name"] = name;
        m["angle"] = angle;
        m["label"] = angle.isEmpty() || angle == QStringLiteral("—") ? name
                     : QStringLiteral("%1 (%2)").arg(name).arg(angle);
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
        if (it.key() == QStringLiteral("type")) continue; // synthetic, not stored in the file
        const JValue* existing = obj->get(it.key());
        if (!existing) continue; // only edit fields that already exist
        updates.append({it.key(), coerceEditedValue(existing, it.value())});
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
    QVector<int> exportColumns;
    for (int col = 0; col < c->model->columnCount(); ++col) {
        const QString label = c->model->headerData(col, Qt::Horizontal, Qt::DisplayRole).toString();
        if (label == QStringLiteral("Picon")) continue;
        exportColumns.append(col);
        hdr << label;
    }
    out << hdr.join(',') << "\n";
    for (int r = 0; r < c->model->rowCount(); ++r) {
        QStringList row;
        for (int col : exportColumns) {
            QString v = c->model->data(c->model->index(r, col), Qt::DisplayRole).toString();
            v.replace('"', """");
            row << ("\"" + v + "\"");
        }
        out << row.join(',') << "\n";
    }
    return true;
}

QString QmlController::openFileDialog() {
    QFileDialog dialog(nullptr, QObject::tr("Open CHMax channel list"));
    dialog.setFileMode(QFileDialog::ExistingFile);
    dialog.setAcceptMode(QFileDialog::AcceptOpen);
    dialog.setDirectory(QDir::homePath());
    dialog.setNameFilter(QStringLiteral("CHMax (*.chl *.CHL)"));
    if (dialog.exec() != QDialog::Accepted) return {};
    return dialog.selectedFiles().value(0);
}

QString QmlController::saveFileDialog() {
    const QString start = filePath().isEmpty()
        ? QDir::homePath() + QStringLiteral("/Untitled.chl") : filePath();
    QFileDialog dialog(nullptr, QObject::tr("Save CHMax channel list"));
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDirectory(QFileInfo(start).absolutePath());
    dialog.selectFile(QFileInfo(start).fileName());
    dialog.setNameFilter(QStringLiteral("CHMax (*.chl *.CHL)"));
    dialog.setDefaultSuffix(QStringLiteral("chl"));
    if (dialog.exec() != QDialog::Accepted) return {};
    return dialog.selectedFiles().value(0);
}

QString QmlController::exportFileDialog() {
    QString start = filePath();
    start.replace(QRegularExpression(QStringLiteral("\\.chl$"), QRegularExpression::CaseInsensitiveOption), QStringLiteral(".csv"));
    if (start.isEmpty()) start = QDir::homePath() + QStringLiteral("/channels.csv");
    QFileDialog dialog(nullptr, QObject::tr("Export CHMax channel list"));
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDirectory(QFileInfo(start).absolutePath());
    dialog.selectFile(QFileInfo(start).fileName());
    dialog.setNameFilter(QStringLiteral("CSV files (*.csv)"));
    dialog.setDefaultSuffix(QStringLiteral("csv"));
    if (dialog.exec() != QDialog::Accepted) return {};
    return dialog.selectedFiles().value(0);
}

QString QmlController::validate() {
    auto* c = current();
    if (!c || !c->doc) return QStringLiteral("No document loaded");
    const QStringList issues = c->doc->validate();
    QStringList lines;
    lines << QStringLiteral("CHMax document");
    lines << QStringLiteral("  Satellites: %1").arg(c->doc->sats.size());
    lines << QStringLiteral("  Transponders: %1").arg(c->doc->tps.size());
    qlonglong tvCount = 0;
    qlonglong radioCount = 0;
    for (const JObjectPtr& channel : c->doc->channels) {
        const QString kind = channel->string("TVType", QStringLiteral("TV"));
        if (kind == QStringLiteral("TV")) ++tvCount;
        else if (kind == QStringLiteral("Radio")) ++radioCount;
    }
    lines << QStringLiteral("  Channels: %1 (TV %2 · Radio %3)")
            .arg(QString::number(c->doc->channels.size()), QString::number(tvCount), QString::number(radioCount));
    lines << QStringLiteral("  Favourites: %1").arg(c->doc->favs.size());
    if (issues.isEmpty()) {
        lines << QStringLiteral("Validation: OK - no issues found");
    } else {
        for (const QString& issue : issues) lines << issue;
        lines << QStringLiteral("%1 issue(s) found").arg(issues.size());
    }
    return lines.join('\n');
}
void QmlController::reload() { auto* c = current(); if (c && !c->doc->path.isEmpty()) { QString p = c->doc->path; c->doc = ChlDocument::load(p); rebuild(); } }
QVariantMap QmlController::t2miSummaryMap() {
    QVariantMap out;
    auto* c = current();
    if (!c || !c->doc) return out;

    // One pass over the channels, grouped by TP.  Channels are only counted as
    // T2-MI when PG or PLP is non-zero, matching t2miInfo() and the file format
    // (a lone payload PID of 0/8191/65535 is just a default, not T2-MI).
    struct T2miAcc {
        int count = 0;
        qlonglong pg = 0;
        qlonglong plp = 0;
        qlonglong pid = 0;
        QVariantList pids;
        QSet<qlonglong> seen;
    };
    QHash<qlonglong, T2miAcc> byTp;
    for (const JObjectPtr& channel : c->doc->channels) {
        const qlonglong pg = channel->integer("t2miPg", 0);
        const qlonglong plp = channel->integer("t2miPlpId", 0);
        if (!pg && !plp) continue;
        T2miAcc& acc = byTp[channel->integer("TPIndex", -1)];
        if (acc.count == 0) {
            acc.pg = pg;
            acc.plp = plp;
            acc.pid = channel->integer("t2miPayloadPid", 0);
        }
        ++acc.count;
        const qlonglong pid = channel->integer("t2miPayloadPid", 0);
        if (!acc.seen.contains(pid)) {
            acc.seen.insert(pid);
            acc.pids.append(static_cast<qlonglong>(pid));
        }
    }
    for (auto it = byTp.constBegin(); it != byTp.constEnd(); ++it) {
        QVariantMap entry;
        entry["count"] = it.value().count;
        entry["pg"] = it.value().pg;
        entry["plp"] = it.value().plp;
        entry["pid"] = it.value().pid;
        entry["pids"] = it.value().pids;
        out[QString::number(it.key())] = entry;
    }
    return out;
}

void QmlController::setMultistream(int tpIndex, int plsNumber, int msTp, int msIsid,
                                   int tsnTp, int tsnId) {
    auto* c = current();
    if (!c || !c->controller || !c->doc) return;
    const JObjectPtr tp = c->doc->tpByIndex.value(tpIndex);
    if (!tp) return;
    QVector<QPair<QString, JValue>> updates{
        {QStringLiteral("plsNumber"), jv(qlonglong(plsNumber))},
        {QStringLiteral("msTp"), jv(qlonglong(msTp))},
        {QStringLiteral("msIsid"), jv(qlonglong(msIsid))},
        {QStringLiteral("tsnTp"), jv(qlonglong(tsnTp))},
        {QStringLiteral("tsnId"), jv(qlonglong(tsnId))},
    };
    c->controller->editObject(tp, updates, QStringLiteral("Multistream parameters"));
}

void QmlController::setT2mi(int tpIndex, int pg, int plp, int pid, bool enable,
                            bool allOnTransponder) {
    auto* c = current();
    if (!c || !c->controller || !c->doc) return;
    QVector<JObjectPtr> targets;
    if (c->mode == EditorMode::Transponders || allOnTransponder) {
        for (const JObjectPtr& channel : c->doc->channels)
            if (channel->integer("TPIndex", -1) == tpIndex) targets.append(channel);
    } else {
        for (int row : c->selectedRows) {
            const JObjectPtr object = c->model ? c->model->objectAt(row) : JObjectPtr();
            if (object && object->type() == QStringLiteral("ch")) targets.append(object);
        }
    }
    if (targets.isEmpty()) return;
    const qlonglong savedPg = enable ? qMax(0, pg) : 0;
    const qlonglong savedPlp = enable ? qMax(0, plp) : 0;
    const qlonglong savedPid = enable ? qMax(0, pid) : 0;
    QVector<QPair<JObjectPtr, QVector<QPair<QString, JValue>>>> edits;
    edits.reserve(targets.size());
    for (const JObjectPtr& channel : targets) {
        edits.append({channel,
                      {{QStringLiteral("t2miPg"), jv(savedPg)},
                       {QStringLiteral("t2miPlpId"), jv(savedPlp)},
                       {QStringLiteral("t2miPayloadPid"), jv(savedPid)}}});
    }
    c->controller->editObjects(edits, QStringLiteral("T2-MI parameters"));
}

static qlonglong satAngleSortValue(const JObjectPtr& sat) {
    if (!sat) return 999999;
    const JValue* value = sat->get("Angle");
    if (!value) return 999999;
    const QString text = value->toString().trimmed();
    bool ok = false;
    const qlonglong angle = text.toLongLong(&ok);
    if (!ok) return 999999;
    // CHMax stores 0..1800 as East, >1800 as West (3600-angle). Sort W->E.
    if (angle > 1800) return -((3600 - angle));
    return angle;
}

static qlonglong channelFreqSortValue(const std::shared_ptr<ChlDocument>& doc, const JObjectPtr& ch) {
    if (!doc || !ch) return 999999999;
    const JObjectPtr tp = doc->tpForChannel(ch);
    if (!tp) return 999999999;
    const JValue* v = tp->get("Freq");
    if (!v) return 999999999;
    bool ok = false;
    const qlonglong n = v->toString().trimmed().toLongLong(&ok);
    return ok ? n : 999999999;
}

void QmlController::moveSatellite(int satIndex, int delta) {
    auto* c = current();
    if (!c || !c->doc) return;
    int pos = -1;
    for (int i = 0; i < c->doc->objects.size(); ++i) {
        const JObjectPtr& obj = c->doc->objects[i];
        if (obj && obj->type() == QStringLiteral("sat") && obj->integer("Index", -1) == satIndex) { pos = i; break; }
    }
    if (pos < 0) return;
    int nextPos = pos + (delta < 0 ? -1 : 1);
    while (nextPos >= 0 && nextPos < c->doc->objects.size()) {
        const JObjectPtr& t = c->doc->objects[nextPos];
        if (t && t->type() == QStringLiteral("sat")) break;
        nextPos += (delta < 0 ? -1 : 1);
    }
    if (nextPos < 0 || nextPos >= c->doc->objects.size()) return;
    const JObjectPtr moving = c->doc->objects[pos];
    const JObjectPtr target = c->doc->objects[nextPos];
    if (!moving || !target) return;
    if (c->controller) c->controller->moveObject(moving, target, QStringLiteral("Move satellite"));
}

void QmlController::sortSatellites(const QString& mode) {
    auto* c = current();
    if (!c || !c->doc || c->doc->sats.size() < 2) return;
    QVector<JObjectPtr> sorted = c->doc->sats;
    if (mode == QStringLiteral("position")) {
        std::stable_sort(sorted.begin(), sorted.end(), [](const JObjectPtr& a, const JObjectPtr& b) {
            const qlonglong aa = satAngleSortValue(a);
            const qlonglong bb = satAngleSortValue(b);
            if (aa != bb) return aa < bb;
            return a->string("Name").toCaseFolded() < b->string("Name").toCaseFolded();
        });
    } else {
        std::stable_sort(sorted.begin(), sorted.end(), [](const JObjectPtr& a, const JObjectPtr& b) {
            const QString an = a->string("Name").toCaseFolded();
            const QString bn = b->string("Name").toCaseFolded();
            if (an != bn) return an < bn;
            return satAngleSortValue(a) < satAngleSortValue(b);
        });
    }

    bool same = true;
    for (int i = 0; i < sorted.size() && i < c->doc->sats.size(); ++i) {
        if (sorted[i].get() != c->doc->sats[i].get()) { same = false; break; }
    }
    if (same) return;

    QVector<JObjectPtr> rebuilt;
    rebuilt.reserve(c->doc->objects.size());
    int satPos = 0;
    for (const JObjectPtr& obj : c->doc->objects) {
        if (obj && obj->type() == QStringLiteral("sat")) {
            if (satPos < sorted.size()) rebuilt.append(sorted[satPos++]);
        } else {
            rebuilt.append(obj);
        }
    }
    while (satPos < sorted.size()) rebuilt.append(sorted[satPos++]);
    c->doc->objects = rebuilt;
    c->doc->reindex();
    c->doc->syncIndex();
    if (c->undo) c->undo->clear();
    c->sortColumn = -1;
    c->sortOrder = Qt::AscendingOrder;
    m_sortColumn = -1;
    m_sortOrder = Qt::AscendingOrder;
    if (c->controller) {
        c->controller->resetSort();
        c->controller->rebuildFromDocument();
    }
    rebuild();
    emit sortChanged();
    emit undoChanged();
}

void QmlController::sortChannels(const QString& mode) {
    auto* c = current();
    if (!c || !c->doc || c->doc->channels.size() < 2) return;
    QVector<JObjectPtr> sorted = c->doc->channels;
    const auto doc = c->doc;
    if (mode == QStringLiteral("frequency")) {
        std::stable_sort(sorted.begin(), sorted.end(), [&doc](const JObjectPtr& a, const JObjectPtr& b) {
            const qlonglong fa = channelFreqSortValue(doc, a);
            const qlonglong fb = channelFreqSortValue(doc, b);
            if (fa != fb) return fa < fb;
            const QString an = a->string("Name").trimmed().toCaseFolded();
            const QString bn = b->string("Name").trimmed().toCaseFolded();
            if (an != bn) return an < bn;
            return a->integer("SID", 0) < b->integer("SID", 0);
        });
    } else if (mode == QStringLiteral("provider")) {
        std::stable_sort(sorted.begin(), sorted.end(), [](const JObjectPtr& a, const JObjectPtr& b) {
            const QString ap = a->string("Provider").trimmed().toCaseFolded();
            const QString bp = b->string("Provider").trimmed().toCaseFolded();
            if (ap != bp) return ap < bp;
            const QString an = a->string("Name").trimmed().toCaseFolded();
            const QString bn = b->string("Name").trimmed().toCaseFolded();
            if (an != bn) return an < bn;
            return a->integer("SID", 0) < b->integer("SID", 0);
        });
    } else if (mode == QStringLiteral("sid")) {
        std::stable_sort(sorted.begin(), sorted.end(), [](const JObjectPtr& a, const JObjectPtr& b) {
            const qlonglong sa = a->integer("SID", 999999999);
            const qlonglong sb = b->integer("SID", 999999999);
            if (sa != sb) return sa < sb;
            return a->string("Name").trimmed().toCaseFolded() < b->string("Name").trimmed().toCaseFolded();
        });
    } else { // name
        std::stable_sort(sorted.begin(), sorted.end(), [&doc](const JObjectPtr& a, const JObjectPtr& b) {
            const QString an = a->string("Name").trimmed().toCaseFolded();
            const QString bn = b->string("Name").trimmed().toCaseFolded();
            if (an != bn) return an < bn;
            const qlonglong fa = channelFreqSortValue(doc, a);
            const qlonglong fb = channelFreqSortValue(doc, b);
            if (fa != fb) return fa < fb;
            return a->integer("SID", 0) < b->integer("SID", 0);
        });
    }

    bool same = true;
    for (int i = 0; i < sorted.size() && i < c->doc->channels.size(); ++i) {
        if (sorted[i].get() != c->doc->channels[i].get()) { same = false; break; }
    }
    if (same) return;

    QVector<JObjectPtr> rebuilt;
    rebuilt.reserve(c->doc->objects.size());
    int chPos = 0;
    for (const JObjectPtr& obj : c->doc->objects) {
        if (obj && obj->type() == QStringLiteral("ch")) {
            if (chPos < sorted.size()) rebuilt.append(sorted[chPos++]);
        } else {
            rebuilt.append(obj);
        }
    }
    while (chPos < sorted.size()) rebuilt.append(sorted[chPos++]);
    c->doc->objects = rebuilt;
    c->doc->reindex();
    c->doc->syncIndex();
    if (c->undo) c->undo->clear();
    c->sortColumn = -1;
    c->sortOrder = Qt::AscendingOrder;
    m_sortColumn = -1;
    m_sortOrder = Qt::AscendingOrder;
    if (c->controller) {
        c->controller->resetSort();
        c->controller->rebuildFromDocument();
    }
    rebuild();
    emit sortChanged();
    emit undoChanged();
}

// Signals needed

// ── AI translation ──────────────────────────────────────────────────
QVariantList QmlController::aiPresets() const {
    QVariantList out;
    for (const AiPresetDef& p : aiPresetDefs()) {
        const QString name = QString::fromUtf8(p.name);
        const QString baseUrl = QString::fromUtf8(p.baseUrl);
        const QString model = QString::fromUtf8(p.model);
        QVariantMap map;
        map[QStringLiteral("id")] = QString::fromLatin1(p.id);
        map[QStringLiteral("name")] = name;
        map[QStringLiteral("baseUrl")] = baseUrl;
        map[QStringLiteral("model")] = model;
        map[QStringLiteral("keyUrl")] = QString::fromUtf8(p.keyUrl);
        map[QStringLiteral("note")] = QString::fromUtf8(p.note);
        map[QStringLiteral("requiresKey")] = p.requiresKey;
        map[QStringLiteral("freeTier")] = p.freeTier;
        if (p.id == QLatin1String("custom")) {
            map[QStringLiteral("label")] = QStringLiteral("Custom — any OpenAI-compatible service");
        } else {
            QString label = name + QStringLiteral(" — ") + model;
            if (p.freeTier) label += QStringLiteral(" · Free");
            map[QStringLiteral("label")] = label;
        }
        out.append(map);
    }
    return out;
}

QVariantList QmlController::aiAgents() const {
    QVariantList out;
    for (const AiAgent& agent : m_aiAgents)
        out.append(aiAgentToMap(agent, true));
    return out;
}

QVariantList QmlController::activeAiAgents() const {
    QVariantList out;
    for (const AiAgent& agent : m_aiAgents) {
        if (!isAiAgentReady(agent)) continue;
        out.append(aiAgentToMap(agent, false));
    }
    return out;
}

QString QmlController::aiConfigFilePath() const {
    return aiConfigPath();
}

void QmlController::loadAiConfig() {
    const QString path = aiConfigPath();
    bool loaded = false;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) {
        const QByteArray data = file.readAll();
        file.close();
        QJsonParseError parseError{};
        const QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
        if (parseError.error == QJsonParseError::NoError && doc.isObject()) {
            const QJsonObject root = doc.object();
            m_aiRetryLimit = qBound(0, root.value(QStringLiteral("retryLimit")).toInt(2), 10);
            m_aiAgents.clear();
            const QJsonArray array = root.value(QStringLiteral("agents")).toArray();
            for (const QJsonValue& value : array) {
                const QJsonObject object = value.toObject();
                AiAgent agent;
                agent.id = object.value(QStringLiteral("id")).toString().trimmed();
                if (agent.id.isEmpty())
                    agent.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
                agent.name = object.value(QStringLiteral("name")).toString().trimmed();
                agent.preset = object.value(QStringLiteral("preset")).toString().trimmed();
                agent.baseUrl = object.value(QStringLiteral("baseUrl")).toString().trimmed();
                agent.model = object.value(QStringLiteral("model")).toString().trimmed();
                agent.apiKey = object.value(QStringLiteral("apiKey")).toString().trimmed();
                agent.enabled = object.value(QStringLiteral("enabled")).toBool(true);
                if (agent.name.isEmpty() && agent.preset.isEmpty()
                    && agent.baseUrl.isEmpty() && agent.model.isEmpty()
                    && agent.apiKey.isEmpty())
                    continue;
                m_aiAgents.append(agent);
            }
            loaded = true;
        }
    }
    if (loaded) return;

    m_aiRetryLimit = 2;
    // Migrate the single-agent QSettings values from 1.0.1 into the JSON file.
    // 1.0.1 wrote its untouched default values on every save, so only migrate
    // when the user actually stored a custom URL, model or API key.
    QSettings s(QStringLiteral("CHMax"), QStringLiteral("CHMaxEditor"));
    const bool hasLegacy = s.contains(QStringLiteral("ai/baseUrl"))
        || s.contains(QStringLiteral("ai/model"))
        || s.contains(QStringLiteral("ai/apiKey"));
    const QString legacyBase = s.value(QStringLiteral("ai/baseUrl")).toString().trimmed();
    const QString legacyModel = s.value(QStringLiteral("ai/model")).toString().trimmed();
    const QString legacyKey = s.value(QStringLiteral("ai/apiKey")).toString().trimmed();
    const QString defaultBase = QStringLiteral("https://api.openai.com/v1");
    const QString defaultModel = QStringLiteral("gpt-4o-mini");
    const bool customLegacy = !legacyKey.isEmpty()
        || (!legacyBase.isEmpty() && legacyBase != defaultBase)
        || (!legacyModel.isEmpty() && legacyModel != defaultModel);
    if (hasLegacy) {
        s.remove(QStringLiteral("ai/baseUrl"));
        s.remove(QStringLiteral("ai/model"));
        s.remove(QStringLiteral("ai/apiKey"));
        s.sync();
    }
    m_aiAgents.clear();
    if (customLegacy) {
        AiAgent agent;
        agent.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        agent.baseUrl = legacyBase.isEmpty() ? defaultBase : legacyBase;
        agent.model = legacyModel.isEmpty() ? defaultModel : legacyModel;
        agent.apiKey = legacyKey;
        agent.enabled = true;
        agent.preset = QStringLiteral("custom");
        for (const AiPresetDef& p : aiPresetDefs()) {
            const QString presetUrl = QString::fromUtf8(p.baseUrl).trimmed();
            if (!presetUrl.isEmpty()
                && presetUrl.compare(agent.baseUrl, Qt::CaseInsensitive) == 0) {
                agent.preset = QString::fromLatin1(p.id);
                break;
            }
        }
        agent.name = presetNameForId(agent.preset);
        if (agent.name.isEmpty()) agent.name = QStringLiteral("AI Agent");
        m_aiAgents.append(agent);
    }
    // A fresh profile intentionally starts with no agents; the user adds one
    // from the preset dropdown in AI Translation Settings.
    saveAiConfig();
}

bool QmlController::saveAiConfig() const {
    const QString path = aiConfigPath();
    const QString dirPath = QFileInfo(path).absolutePath();
    if (!QDir().mkpath(dirPath)) return false;
    QJsonArray array;
    for (const AiAgent& agent : m_aiAgents) {
        QJsonObject object;
        object[QStringLiteral("id")] = agent.id;
        object[QStringLiteral("name")] = agent.name;
        object[QStringLiteral("preset")] = agent.preset;
        object[QStringLiteral("baseUrl")] = agent.baseUrl;
        object[QStringLiteral("model")] = agent.model;
        object[QStringLiteral("apiKey")] = agent.apiKey;
        object[QStringLiteral("enabled")] = agent.enabled;
        array.append(object);
    }
    QJsonObject root;
    root[QStringLiteral("version")] = 1;
    root[QStringLiteral("retryLimit")] = m_aiRetryLimit;
    root[QStringLiteral("agents")] = array;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!file.commit()) return false;
#ifndef Q_OS_WIN
    QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
#endif
    return true;
}

bool QmlController::saveAiSettings(const QVariantList& agents, int retryLimit) {
    QVector<AiAgent> next;
    next.reserve(agents.size());
    QSet<QString> ids;
    for (const QVariant& value : agents) {
        const QVariantMap map = value.toMap();
        AiAgent agent;
        agent.id = map.value(QStringLiteral("id")).toString().trimmed();
        if (agent.id.isEmpty() || ids.contains(agent.id))
            agent.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        ids.insert(agent.id);
        agent.name = map.value(QStringLiteral("name")).toString().trimmed();
        agent.preset = map.value(QStringLiteral("preset")).toString().trimmed();
        agent.baseUrl = map.value(QStringLiteral("baseUrl")).toString().trimmed();
        agent.model = map.value(QStringLiteral("model")).toString().trimmed();
        agent.apiKey = map.value(QStringLiteral("apiKey")).toString().trimmed();
        agent.enabled = map.value(QStringLiteral("enabled"), true).toBool();
        if (agent.name.isEmpty()) {
            agent.name = presetNameForId(agent.preset);
            if (agent.name.isEmpty()) agent.name = QStringLiteral("AI Agent");
        }
        next.append(agent);
    }
    m_aiAgents = next;
    m_aiRetryLimit = qBound(0, retryLimit, 10);
    const bool saved = saveAiConfig();
    emit aiSettingsChanged();
    if (!saved)
        emit errorOccurred(tr("Could not save AI settings to %1").arg(aiConfigPath()));
    return saved;
}

void QmlController::testAiConnection(const QString& baseUrl, const QString& model,
                                     const QString& apiKey, const QString& requestId) {
    if (m_aiTestReply) {
        QNetworkReply* previous = m_aiTestReply;
        m_aiTestReply = nullptr;
        disconnect(previous, nullptr, this, nullptr);
        previous->abort();
        previous->deleteLater();
    }
    const QUrl endpoint = chatEndpoint(baseUrl);
    const QString trimmedModel = model.trimmed();
    if (!endpoint.isValid() || endpoint.scheme().isEmpty()) {
        emit aiTestFinished(false,
            tr("Enter a valid base URL (for example https://api.openai.com/v1)."),
            requestId);
        return;
    }
    if (trimmedModel.isEmpty()) {
        emit aiTestFinished(false, tr("Enter a model name."), requestId);
        return;
    }
    if (!m_network) m_network = new QNetworkAccessManager(this);

    QNetworkRequest request(endpoint);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Accept", "application/json");
    const QString key = apiKey.trimmed();
    if (!key.isEmpty())
        request.setRawHeader("Authorization", QByteArray("Bearer ") + key.toUtf8());
    const QByteArray body = chatRequestBody(trimmedModel,
        QStringLiteral("You are a connection test. Reply with the single word OK and nothing else."),
        QStringLiteral("OK"));
    QNetworkReply* reply = m_network->post(request, body);
    m_aiTestReply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply, trimmedModel, requestId] {
        if (reply != m_aiTestReply) { reply->deleteLater(); return; }
        m_aiTestReply = nullptr;
        const QByteArray payload = reply->readAll();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QNetworkReply::NetworkError netError = reply->error();
        const QString netErrorText = reply->errorString();
        reply->deleteLater();
        if (netError != QNetworkReply::NoError || status >= 400) {
            const QString fallback = status > 0
                ? tr("HTTP %1").arg(status)
                : (netErrorText.isEmpty() ? tr("Network error") : netErrorText);
            emit aiTestFinished(false, apiErrorMessage(payload, fallback), requestId);
            return;
        }
        QString parseError;
        const QString content = chatCompletionContent(payload, &parseError);
        if (!parseError.isEmpty()) {
            emit aiTestFinished(false, parseError, requestId);
            return;
        }
        QString preview = content.trimmed();
        preview.replace('\n', ' ');
        if (preview.size() > 40) preview = preview.left(40) + QStringLiteral("…");
        QString message = tr("Connected to %1").arg(trimmedModel);
        if (!preview.isEmpty()) message += tr(" — reply: %1").arg(preview);
        emit aiTestFinished(true, message, requestId);
    });
}

QVariantMap QmlController::nameTranslationStats() {
    QVariantMap out;
    int total = 0;
    int channels = 0;
    QSet<QString> unique;
    const DocState* state = current();
    if (state && state->doc) {
        for (const JObjectPtr& channel : state->doc->channels) {
            if (!channel) continue;
            ++total;
            const QString name = channel->string(QStringLiteral("Name"));
            if (!isTranslatableChannelName(name)) continue;
            ++channels;
            unique.insert(name);
        }
    }
    out[QStringLiteral("total")] = total;
    out[QStringLiteral("channels")] = channels;
    out[QStringLiteral("unique")] = unique.size();
    return out;
}

void QmlController::startNameTranslation() {
    if (m_translateRunning) return;
    m_translateAgents.clear();
    for (const AiAgent& agent : m_aiAgents) {
        if (isAiAgentReady(agent)) m_translateAgents.append(agent);
    }
    if (m_translateAgents.isEmpty()) {
        emit translationFinished(QVariantList(),
            tr("Enable at least one AI agent with a valid base URL and model in AI Translation Settings."));
        return;
    }
    const DocState* state = current();
    if (!state || !state->doc || state->doc->channels.isEmpty()) {
        m_translateAgents.clear();
        emit translationFinished(QVariantList(),
            tr("Load a channel list with channels before translating names."));
        return;
    }

    m_translateDoc = state->doc;
    m_translateTargets.clear();
    m_translateUniqueNames.clear();
    QSet<QString> seen;
    for (const JObjectPtr& channel : state->doc->channels) {
        if (!channel) continue;
        const QString name = channel->string(QStringLiteral("Name"));
        if (!isTranslatableChannelName(name)) continue;
        m_translateTargets.append({channel, name});
        if (!seen.contains(name)) {
            seen.insert(name);
            m_translateUniqueNames.append(name);
        }
    }
    if (m_translateUniqueNames.isEmpty()) {
        m_translateDoc.reset();
        m_translateTargets.clear();
        m_translateAgents.clear();
        emit translationFinished(QVariantList(),
            tr("No English/Latin channel names were found to translate."));
        return;
    }

    m_translateRunning = true;
    m_translateCancelled = false;
    m_translateRetryTimer.stop();
    m_translateAgentIndex = 0;
    m_translateRetryCount = 0;
    m_translateTranslations = QVector<QString>(m_translateUniqueNames.size());
    m_translateNextIndex = 0;
    m_translateDoneCount = 0;
    m_translateTotal = m_translateUniqueNames.size();
    emit translationProgress(0, m_translateTotal,
        tr("Translating %1 unique names via %2…")
            .arg(m_translateTotal)
            .arg(aiAgentLabel(m_translateAgents.first())));
    sendTranslationBatch();
}

void QmlController::cancelNameTranslation() {
    if (!m_translateRunning) return;
    m_translateCancelled = true;
    m_translateRetryTimer.stop();
    if (m_translateReply) {
        QNetworkReply* reply = m_translateReply;
        m_translateReply = nullptr;
        disconnect(reply, nullptr, this, nullptr);
        reply->abort();
        reply->deleteLater();
    }
    finishTranslation(tr("Translation cancelled."));
}

void QmlController::sendTranslationBatch() {
    if (!m_translateRunning) return;
    m_translateRetryTimer.stop();
    if (m_translateNextIndex >= m_translateTotal) {
        finishTranslation(QString());
        return;
    }
    if (m_translateAgentIndex < 0 || m_translateAgentIndex >= m_translateAgents.size()) {
        finishTranslation(tr("No active AI agents are available."));
        return;
    }
    if (m_translateReply) {
        QNetworkReply* stale = m_translateReply;
        m_translateReply = nullptr;
        disconnect(stale, nullptr, this, nullptr);
        stale->abort();
        stale->deleteLater();
    }
    if (!m_network) m_network = new QNetworkAccessManager(this);

    const AiAgent agent = m_translateAgents.at(m_translateAgentIndex);
    const int end = qMin(m_translateTotal, m_translateNextIndex + kTranslationBatchSize);
    QString namesJson = QStringLiteral("[");
    for (int i = m_translateNextIndex; i < end; ++i) {
        if (i > m_translateNextIndex) namesJson += QStringLiteral(", ");
        namesJson += jsonEscape(m_translateUniqueNames.at(i));
    }
    namesJson += QLatin1Char(']');

    const QString systemPrompt = QStringLiteral(
        "You translate satellite TV channel names into Arabic for a receiver channel list.\n"
        "Rules:\n"
        "- Translate the channel name into natural, concise Arabic.\n"
        "- Keep numbers, punctuation and symbols (+, |, /, \\, -, &, parentheses) unchanged.\n"
        "- Keep technical quality tags (HD, FHD, UHD, 4K, SD, HEVC) unchanged.\n"
        "- Keep brand names and proper nouns that are not normally translated (e.g. beIN, MBC, Netflix) unchanged.\n"
        "- Do not add explanations, notes, or quotation marks.\n"
        "- Return ONLY a valid JSON array of strings: one Arabic translation per input name, in the same order.");
    const QString userPrompt =
        QStringLiteral("Translate these %1 channel names to Arabic. Return only a JSON array of %1 strings in the same order:\n")
            .arg(end - m_translateNextIndex) + namesJson;

    QNetworkRequest request(chatEndpoint(agent.baseUrl));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Accept", "application/json");
    const QString key = agent.apiKey.trimmed();
    if (!key.isEmpty())
        request.setRawHeader("Authorization", QByteArray("Bearer ") + key.toUtf8());
    const QByteArray body = chatRequestBody(agent.model.trimmed(), systemPrompt, userPrompt);
    QNetworkReply* reply = m_network->post(request, body);
    m_translateReply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        if (reply != m_translateReply) { reply->deleteLater(); return; }
        m_translateReply = nullptr;
        onTranslationReply(reply);
    });
}

void QmlController::onTranslationReply(QNetworkReply* reply) {
    const QByteArray payload = reply->readAll();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QNetworkReply::NetworkError netError = reply->error();
    const QString netErrorText = reply->errorString();
    reply->deleteLater();
    if (!m_translateRunning) return;
    if (m_translateCancelled) {
        finishTranslation(tr("Translation cancelled."));
        return;
    }
    if (m_translateAgentIndex < 0 || m_translateAgentIndex >= m_translateAgents.size()) {
        finishTranslation(tr("No active AI agents are available."));
        return;
    }
    if (netError != QNetworkReply::NoError || status >= 400) {
        const QString fallback = status > 0
            ? tr("HTTP %1").arg(status)
            : (netErrorText.isEmpty() ? tr("Network error") : netErrorText);
        const QString message = apiErrorMessage(payload, fallback);
        bool retryable = true;
        if (status >= 400 && status < 500
            && status != 408 && status != 409 && status != 425 && status != 429)
            retryable = false;
        handleTranslationFailure(message, retryable);
        return;
    }

    QString error;
    const QString content = chatCompletionContent(payload, &error);
    if (!error.isEmpty()) {
        handleTranslationFailure(error, true);
        return;
    }
    const int expected = qMin(m_translateTotal, m_translateNextIndex + kTranslationBatchSize)
        - m_translateNextIndex;
    QVector<QString> translations;
    if (!parseNameTranslations(content, expected, &translations, &error)) {
        handleTranslationFailure(error, true);
        return;
    }
    for (int i = 0; i < translations.size(); ++i)
        m_translateTranslations[m_translateNextIndex + i] = translations.at(i);
    m_translateNextIndex += translations.size();
    m_translateDoneCount = m_translateNextIndex;
    m_translateRetryCount = 0;
    const QString label = aiAgentLabel(m_translateAgents.at(m_translateAgentIndex));
    emit translationProgress(m_translateDoneCount, m_translateTotal,
        tr("Translated %1 of %2 unique names via %3…")
            .arg(m_translateDoneCount).arg(m_translateTotal).arg(label));
    sendTranslationBatch();
}

void QmlController::handleTranslationFailure(const QString& error, bool retryable) {
    if (!m_translateRunning) return;
    if (m_translateAgentIndex < 0 || m_translateAgentIndex >= m_translateAgents.size()) {
        finishTranslation(error);
        return;
    }
    const QString failedLabel = aiAgentLabel(m_translateAgents.at(m_translateAgentIndex));
    if (retryable && m_translateRetryCount < m_aiRetryLimit) {
        ++m_translateRetryCount;
        emit translationProgress(m_translateDoneCount, m_translateTotal,
            tr("%1 failed: %2 — retrying (%3/%4)…")
                .arg(failedLabel).arg(error)
                .arg(m_translateRetryCount).arg(m_aiRetryLimit));
        m_translateRetryTimer.start(qMin(2000, 400 * m_translateRetryCount));
        return;
    }
    ++m_translateAgentIndex;
    m_translateRetryCount = 0;
    if (m_translateAgentIndex >= m_translateAgents.size()) {
        finishTranslation(tr("All active AI agents failed. %1: %2")
                              .arg(failedLabel).arg(error));
        return;
    }
    const QString nextLabel = aiAgentLabel(m_translateAgents.at(m_translateAgentIndex));
    emit translationProgress(m_translateDoneCount, m_translateTotal,
        tr("%1 failed: %2 — switching to %3…")
            .arg(failedLabel).arg(error).arg(nextLabel));
    sendTranslationBatch();
}

void QmlController::finishTranslation(const QString& error) {
    m_translateRetryTimer.stop();
    m_translateRunning = false;
    m_translateCancelled = false;
    if (m_translateReply) {
        QNetworkReply* reply = m_translateReply;
        m_translateReply = nullptr;
        disconnect(reply, nullptr, this, nullptr);
        reply->abort();
        reply->deleteLater();
    }
    QVariantList rows;
    const int count = qMin(m_translateUniqueNames.size(), m_translateTranslations.size());
    for (int i = 0; i < count; ++i) {
        if (m_translateTranslations.at(i).trimmed().isEmpty()) continue;
        QVariantMap row;
        row[QStringLiteral("name")] = m_translateUniqueNames.at(i);
        row[QStringLiteral("translation")] = m_translateTranslations.at(i);
        rows.append(row);
    }
    m_translateAgents.clear();
    m_translateAgentIndex = 0;
    m_translateRetryCount = 0;
    if (rows.isEmpty() && !error.isEmpty()) {
        m_translateTargets.clear();
        m_translateDoc.reset();
    }
    emit translationFinished(rows, error);
}

bool QmlController::applyNameTranslations(const QVariantMap& translations) {
    DocState* state = current();
    if (!state || !state->controller || !state->doc || !m_translateDoc
        || state->doc.get() != m_translateDoc.get()) {
        emit errorOccurred(tr("The translated channel list is no longer active."));
        return false;
    }
    QVector<QPair<JObjectPtr, QVector<QPair<QString, JValue>>>> edits;
    for (const auto& target : m_translateTargets) {
        const JObjectPtr& object = target.first;
        const QString& original = target.second;
        if (!object || object->string(QStringLiteral("Name")) != original) continue;
        const auto it = translations.constFind(original);
        if (it == translations.constEnd()) continue;
        const QString translated = it.value().toString().trimmed();
        if (translated.isEmpty() || translated == original) continue;
        QVector<QPair<QString, JValue>> updates;
        updates.append({QStringLiteral("Name"), jv(translated)});
        edits.append({object, updates});
    }
    if (edits.isEmpty()) {
        emit errorOccurred(tr("No translated names were selected to apply."));
        return false;
    }
    state->controller->editObjects(edits, tr("Translate names to Arabic"));
    m_translateTargets.clear();
    m_translateDoc.reset();
    return true;
}
