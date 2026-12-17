#include "json.h"

#include <QStringList>
#include <QtGlobal>
#include <cmath>

JValue::~JValue() = default;

JValue JValue::nullValue() { return JValue(); }

JValue JValue::boolValue(bool value) {
    JValue v;
    v.m_type = Type::Bool;
    v.m_bool = value;
    return v;
}

JValue JValue::number(qlonglong value) {
    JValue v;
    v.m_type = Type::Number;
    v.m_int = value;
    v.m_double = double(value);
    v.m_isInt = true;
    v.m_raw = QString::number(value);
    return v;
}

JValue JValue::number(double value) {
    JValue v;
    v.m_type = Type::Number;
    v.m_double = value;
    v.m_int = qlonglong(value);
    v.m_isInt = false;
    if (std::isfinite(value) && std::floor(value) == value && std::fabs(value) < 9.0e15) {
        v.m_raw = QString::number(qlonglong(value));
    } else {
        v.m_raw = QString::number(value, 'g', 15);
    }
    return v;
}

JValue JValue::parsedNumber(const QString& raw, bool isDouble) {
    JValue v;
    v.m_type = Type::Number;
    v.m_raw = raw;
    if (isDouble) {
        v.m_isInt = false;
        v.m_double = raw.toDouble();
        v.m_int = qlonglong(v.m_double);
    } else {
        bool ok = false;
        v.m_int = raw.toLongLong(&ok);
        if (!ok) {
            v.m_isInt = false;
            v.m_double = raw.toDouble();
            v.m_int = qlonglong(v.m_double);
        } else {
            v.m_isInt = true;
            v.m_double = double(v.m_int);
        }
    }
    return v;
}

JValue JValue::string(const QString& value) {
    JValue v;
    v.m_type = Type::String;
    v.m_string = value;
    return v;
}

JValue JValue::arrayValue(const QVector<JValue>& value) {
    JValue v;
    v.m_type = Type::Array;
    v.m_array = value;
    return v;
}

JValue JValue::objectValue(const std::shared_ptr<JObject>& value) {
    JValue v;
    v.m_type = Type::Object;
    v.m_object = value ? value : std::make_shared<JObject>();
    return v;
}

bool JValue::toBool(bool fallback) const {
    if (m_type == Type::Bool) return m_bool;
    if (m_type == Type::Number) return m_int != 0;
    if (m_type == Type::String) {
        const QString s = m_string.trimmed().toLower();
        if (s == "1" || s == "true" || s == "yes") return true;
        if (s == "0" || s == "false" || s == "no" || s.isEmpty()) return false;
    }
    return fallback;
}

qlonglong JValue::toInt(qlonglong fallback) const {
    if (m_type == Type::Number) return m_isInt ? m_int : qlonglong(m_double);
    if (m_type == Type::Bool) return m_bool ? 1 : 0;
    if (m_type == Type::String) {
        bool ok = false;
        qlonglong value = m_string.trimmed().toLongLong(&ok);
        if (ok) return value;
        double d = m_string.trimmed().toDouble(&ok);
        if (ok) return qlonglong(d);
    }
    return fallback;
}

double JValue::toDouble(double fallback) const {
    if (m_type == Type::Number) return m_double;
    if (m_type == Type::Bool) return m_bool ? 1.0 : 0.0;
    if (m_type == Type::String) {
        bool ok = false;
        double value = m_string.trimmed().toDouble(&ok);
        return ok ? value : fallback;
    }
    return fallback;
}

QString JValue::toString(const QString& fallback) const {
    if (m_type == Type::String) return m_string;
    if (m_type == Type::Number) return m_raw;
    if (m_type == Type::Bool) return m_bool ? "true" : "false";
    if (m_type == Type::Null) return fallback;
    return fallback;
}

QString JValue::toDisplayString() const {
    if (m_type == Type::Null) return QStringLiteral("—");
    if (m_type == Type::Bool) return m_bool ? "true" : "false";
    if (m_type == Type::Number) return m_raw;
    if (m_type == Type::String) return m_string;
    if (m_type == Type::Array) return QStringLiteral("[%1]").arg(m_array.size());
    if (m_type == Type::Object) return QStringLiteral("{…}");
    return {};
}

bool JValue::equals(const JValue& other) const {
    if (m_type != other.m_type) return false;
    switch (m_type) {
    case Type::Null: return true;
    case Type::Bool: return m_bool == other.m_bool;
    case Type::Number:
        if (m_isInt && other.m_isInt) return m_int == other.m_int;
        return m_double == other.m_double;
    case Type::String: return m_string == other.m_string;
    case Type::Array:
        if (m_array.size() != other.m_array.size()) return false;
        for (int i = 0; i < m_array.size(); ++i)
            if (!m_array[i].equals(other.m_array[i])) return false;
        return true;
    case Type::Object: {
        if (!m_object || !other.m_object) return m_object == other.m_object;
        if (m_object->fields.size() != other.m_object->fields.size()) return false;
        for (const auto& pair : m_object->fields) {
            const JValue* rhs = other.m_object->get(pair.first);
            if (!rhs || !pair.second.equals(*rhs)) return false;
        }
        return true;
    }
    }
    return false;
}

JValue JValue::clone() const {
    JValue copy;
    copy.m_type = m_type;
    copy.m_bool = m_bool;
    copy.m_int = m_int;
    copy.m_double = m_double;
    copy.m_isInt = m_isInt;
    copy.m_raw = m_raw;
    copy.m_string = m_string;
    copy.m_array.reserve(m_array.size());
    for (const JValue& item : m_array) copy.m_array.append(item.clone());
    if (m_object) {
        copy.m_object = std::make_shared<JObject>();
        copy.m_object->fields.reserve(m_object->fields.size());
        for (const auto& pair : m_object->fields)
            copy.m_object->fields.append({pair.first, pair.second.clone()});
    }
    return copy;
}

const JValue* JObject::get(const QString& key) const {
    for (const auto& pair : fields)
        if (pair.first == key) return &pair.second;
    return nullptr;
}

JValue* JObject::get(const QString& key) {
    for (auto& pair : fields)
        if (pair.first == key) return &pair.second;
    return nullptr;
}

bool JObject::contains(const QString& key) const { return get(key) != nullptr; }

void JObject::set(const QString& key, const JValue& value) {
    if (JValue* existing = get(key)) {
        *existing = value;
    } else {
        fields.append({key, value});
    }
}

void JObject::setNull(const QString& key) { set(key, JValue::nullValue()); }
void JObject::remove(const QString& key) {
    for (int i = 0; i < fields.size(); ++i) {
        if (fields[i].first == key) {
            fields.removeAt(i);
            return;
        }
    }
}

QString JObject::string(const QString& key, const QString& fallback) const {
    const JValue* value = get(key);
    return value ? value->toString(fallback) : fallback;
}

qlonglong JObject::integer(const QString& key, qlonglong fallback) const {
    const JValue* value = get(key);
    return value ? value->toInt(fallback) : fallback;
}

bool JObject::boolean(const QString& key, bool fallback) const {
    const JValue* value = get(key);
    return value ? value->toBool(fallback) : fallback;
}

JValue JObject::value(const QString& key) const {
    const JValue* found = get(key);
    return found ? found->clone() : JValue::nullValue();
}

QSharedPointer<JObject> JObject::clone() const {
    auto copy = QSharedPointer<JObject>::create();
    copy->fields.reserve(fields.size());
    for (const auto& pair : fields)
        copy->fields.append({pair.first, pair.second.clone()});
    return copy;
}

namespace {

class Parser {
public:
    explicit Parser(const QString& text) : m_text(text) {}

    QVector<JObjectPtr> parseStream(QString* error) {
        QVector<JObjectPtr> objects;
        if (!m_text.isEmpty() && m_text.at(0) == QChar(0xfeff)) m_pos = 1;
        while (true) {
            skipSpace();
            if (m_pos >= m_text.size()) break;
            const int start = m_pos;
            JValue value = parseValue(error);
            if (error && !error->isEmpty()) return {};
            if (!value.isObject() || !value.object()) {
                if (error) *error = QStringLiteral("Expected an object near character %1").arg(start);
                return {};
            }
            objects.append(value.object());
        }
        return objects;
    }

    bool parseSingle(QString* error, JValue* value) {
        skipSpace();
        if (m_pos >= m_text.size()) {
            fail(error, QStringLiteral("Unexpected end of file"));
            return false;
        }
        JValue parsed = parseValue(error);
        if (error && !error->isEmpty()) return false;
        skipSpace();
        if (m_pos != m_text.size()) {
            fail(error, QStringLiteral("Unexpected trailing content"));
            return false;
        }
        if (value) *value = parsed;
        return true;
    }

private:
    QChar peek() const { return m_pos < m_text.size() ? m_text.at(m_pos) : QChar(); }
    bool consume(QChar ch) {
        if (peek() == ch) { ++m_pos; return true; }
        return false;
    }
    void skipSpace() {
        while (m_pos < m_text.size() && m_text.at(m_pos).isSpace()) ++m_pos;
    }
    void fail(QString* error, const QString& message) {
        if (error && error->isEmpty())
            *error = QStringLiteral("%1 near character %2").arg(message).arg(m_pos);
    }

    JValue parseValue(QString* error) {
        skipSpace();
        if (m_pos >= m_text.size()) {
            fail(error, QStringLiteral("Unexpected end of file"));
            return {};
        }
        const QChar ch = peek();
        if (ch == '{') return parseObject(error);
        if (ch == '[') return parseArray(error);
        if (ch == '"') return JValue::string(parseString(error));
        if (ch == 't') {
            if (m_text.mid(m_pos, 4) == "true") { m_pos += 4; return JValue::boolValue(true); }
            fail(error, QStringLiteral("Invalid token"));
            return {};
        }
        if (ch == 'f') {
            if (m_text.mid(m_pos, 5) == "false") { m_pos += 5; return JValue::boolValue(false); }
            fail(error, QStringLiteral("Invalid token"));
            return {};
        }
        if (ch == 'n') {
            if (m_text.mid(m_pos, 4) == "null") { m_pos += 4; return JValue::nullValue(); }
            fail(error, QStringLiteral("Invalid token"));
            return {};
        }
        if (ch == '-' || (ch >= '0' && ch <= '9')) return parseNumber(error);
        fail(error, QStringLiteral("Unexpected character"));
        return {};
    }

    JValue parseObject(QString* error) {
        auto object = std::make_shared<JObject>();
        consume('{');
        skipSpace();
        if (consume('}')) return JValue::objectValue(object);
        while (true) {
            skipSpace();
            if (peek() != '"') {
                fail(error, QStringLiteral("Expected a string key"));
                return {};
            }
            const QString key = parseString(error);
            if (error && !error->isEmpty()) return {};
            skipSpace();
            if (!consume(':')) {
                fail(error, QStringLiteral("Expected ':'"));
                return {};
            }
            JValue value = parseValue(error);
            if (error && !error->isEmpty()) return {};
            object->fields.append({key, value});
            skipSpace();
            if (consume('}')) break;
            if (!consume(',')) {
                fail(error, QStringLiteral("Expected ',' or '}'"));
                return {};
            }
        }
        return JValue::objectValue(object);
    }

    JValue parseArray(QString* error) {
        QVector<JValue> values;
        consume('[');
        skipSpace();
        if (consume(']')) return JValue::arrayValue(values);
        while (true) {
            JValue value = parseValue(error);
            if (error && !error->isEmpty()) return {};
            values.append(value);
            skipSpace();
            if (consume(']')) break;
            if (!consume(',')) {
                fail(error, QStringLiteral("Expected ',' or ']'"));
                return {};
            }
        }
        return JValue::arrayValue(values);
    }

    QString parseString(QString* error) {
        QString out;
        if (!consume('"')) {
            fail(error, QStringLiteral("Expected a string"));
            return out;
        }
        while (m_pos < m_text.size()) {
            const QChar ch = m_text.at(m_pos++);
            if (ch == '"') return out;
            if (ch != '\\') {
                out.append(ch);
                continue;
            }
            if (m_pos >= m_text.size()) {
                fail(error, QStringLiteral("Unterminated escape"));
                return {};
            }
            const QChar esc = m_text.at(m_pos++);
            switch (esc.unicode()) {
            case '"': out.append('"'); break;
            case '\\': out.append('\\'); break;
            case '/': out.append('/'); break;
            case 'b': out.append('\b'); break;
            case 'f': out.append('\f'); break;
            case 'n': out.append('\n'); break;
            case 'r': out.append('\r'); break;
            case 't': out.append('\t'); break;
            case 'u': {
                uint code = parseHex4(error);
                if (error && !error->isEmpty()) return {};
                if (code >= 0xd800 && code <= 0xdbff && m_text.mid(m_pos, 2) == "\\u") {
                    m_pos += 2;
                    uint low = parseHex4(error);
                    if (error && !error->isEmpty()) return {};
                    if (low >= 0xdc00 && low <= 0xdfff)
                        code = 0x10000 + ((code - 0xd800) << 10) + (low - 0xdc00);
                }
                if (QChar::requiresSurrogates(code)) {
                    out.append(QChar(QChar::highSurrogate(code)));
                    out.append(QChar(QChar::lowSurrogate(code)));
                } else {
                    out.append(QChar(ushort(code)));
                }
                break;
            }
            default:
                fail(error, QStringLiteral("Invalid escape"));
                return {};
            }
        }
        fail(error, QStringLiteral("Unterminated string"));
        return {};
    }

    uint parseHex4(QString* error) {
        if (m_pos + 4 > m_text.size()) {
            fail(error, QStringLiteral("Incomplete unicode escape"));
            return 0;
        }
        bool ok = false;
        const uint value = m_text.mid(m_pos, 4).toUInt(&ok, 16);
        if (!ok) {
            fail(error, QStringLiteral("Invalid unicode escape"));
            return 0;
        }
        m_pos += 4;
        return value;
    }

    JValue parseNumber(QString* error) {
        const int start = m_pos;
        if (peek() == '-') ++m_pos;
        while (peek() >= '0' && peek() <= '9') ++m_pos;
        bool isDouble = false;
        if (peek() == '.') {
            isDouble = true;
            ++m_pos;
            while (peek() >= '0' && peek() <= '9') ++m_pos;
        }
        if (peek() == 'e' || peek() == 'E') {
            isDouble = true;
            ++m_pos;
            if (peek() == '+' || peek() == '-') ++m_pos;
            while (peek() >= '0' && peek() <= '9') ++m_pos;
        }
        const QString raw = m_text.mid(start, m_pos - start);
        bool ok = true;
        if (raw.isEmpty() || raw == "-") ok = false;
        if (ok && !isDouble) raw.toLongLong(&ok);
        if (!ok) {
            fail(error, QStringLiteral("Invalid number"));
            return {};
        }
        return JValue::parsedNumber(raw, isDouble);
    }

    QString m_text;
    int m_pos = 0;
};

} // namespace

QVector<JObjectPtr> parseJsonStream(const QString& text, QString* error) {
    if (error) error->clear();
    Parser parser(text);
    return parser.parseStream(error);
}

bool parseJsonValue(const QString& text, JValue* value, QString* error) {
    if (error) error->clear();
    Parser parser(text);
    return parser.parseSingle(error, value);
}

QString jsonEscape(const QString& text) {
    QString out;
    out.reserve(text.size() + 2);
    out.append('"');
    for (QChar ch : text) {
        const ushort code = ch.unicode();
        switch (code) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (code < 0x20) {
                out += QStringLiteral("\\u%1").arg(code, 4, 16, QChar('0'));
            } else {
                out.append(ch);
            }
        }
    }
    out.append('"');
    return out;
}

QString formatJsonValue(const JValue& value, int level) {
    switch (value.type()) {
    case JValue::Type::Null: return QStringLiteral("null");
    case JValue::Type::Bool: return value.toBool() ? "true" : "false";
    case JValue::Type::Number: return value.rawNumber();
    case JValue::Type::String: return jsonEscape(value.toString());
    case JValue::Type::Array: {
        const auto& items = value.items();
        if (items.isEmpty()) return QStringLiteral("[ ]");
        QStringList parts;
        parts.reserve(items.size());
        for (const JValue& item : items) parts.append(formatJsonValue(item, level));
        return QStringLiteral("[ ") + parts.join(QStringLiteral(", ")) + QStringLiteral(" ]");
    }
    case JValue::Type::Object: {
        const auto object = value.object();
        if (!object || object->fields.isEmpty()) return QStringLiteral("{}");
        QString out = QStringLiteral("{\n");
        for (int i = 0; i < object->fields.size(); ++i) {
            const auto& pair = object->fields[i];
            out += QString(2 * (level + 1), QChar(' '));
            out += jsonEscape(pair.first);
            out += QStringLiteral(" : ");
            out += formatJsonValue(pair.second, level + 1);
            if (i + 1 < object->fields.size()) out += QChar(',');
            out += QChar('\n');
        }
        out += QString(2 * level, QChar(' '));
        out += QChar('}');
        return out;
    }
    }
    return {};
}

QString dumpJsonObject(const JObjectPtr& object) {
    if (!object) return QStringLiteral("{}");
    return formatJsonValue(JValue::objectValue(object), 0);
}

QString dumpJsonObjects(const QVector<JObjectPtr>& objects, bool bom) {
    QString out;
    if (bom) out.append(QChar(0xfeff));
    for (const JObjectPtr& object : objects) {
        out += dumpJsonObject(object);
        out += QStringLiteral("\r\n");
    }
    return out;
}

JValue jv(const QString& value) { return JValue::string(value); }
JValue jv(const char* value) { return JValue::string(QString::fromUtf8(value)); }
JValue jv(bool value) { return JValue::boolValue(value); }
JValue jv(int value) { return JValue::number(qlonglong(value)); }
JValue jv(qlonglong value) { return JValue::number(value); }
JValue jv(double value) { return JValue::number(value); }
JValue jvNull() { return JValue::nullValue(); }
