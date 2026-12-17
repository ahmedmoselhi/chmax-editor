#pragma once

#include <QString>
#include <QVector>
#include <QPair>
#include <QSharedPointer>
#include <memory>

struct JObject;

class JValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    JValue() = default;
    JValue(const JValue&) = default;
    JValue& operator=(const JValue&) = default;
    ~JValue();

    static JValue nullValue();
    static JValue boolValue(bool value);
    static JValue number(qlonglong value);
    static JValue number(double value);
    static JValue parsedNumber(const QString& raw, bool isDouble);
    static JValue string(const QString& value);
    static JValue arrayValue(const QVector<JValue>& value = {});
    static JValue objectValue(const std::shared_ptr<JObject>& value = {});

    Type type() const { return m_type; }
    bool isNull() const { return m_type == Type::Null; }
    bool isBool() const { return m_type == Type::Bool; }
    bool isNumber() const { return m_type == Type::Number; }
    bool isString() const { return m_type == Type::String; }
    bool isArray() const { return m_type == Type::Array; }
    bool isObject() const { return m_type == Type::Object; }

    bool toBool(bool fallback = false) const;
    qlonglong toInt(qlonglong fallback = 0) const;
    double toDouble(double fallback = 0.0) const;
    QString toString(const QString& fallback = {}) const;
    QString toDisplayString() const;
    QString rawNumber() const { return m_raw; }
    const QVector<JValue>& items() const { return m_array; }
    QVector<JValue>& items() { return m_array; }
    std::shared_ptr<JObject> object() const { return m_object; }

    bool equals(const JValue& other) const;
    JValue clone() const;

private:
    Type m_type = Type::Null;
    bool m_bool = false;
    qlonglong m_int = 0;
    double m_double = 0.0;
    bool m_isInt = true;
    QString m_raw;
    QString m_string;
    QVector<JValue> m_array;
    std::shared_ptr<JObject> m_object;
};

struct JObject {
    QVector<QPair<QString, JValue>> fields;

    const JValue* get(const QString& key) const;
    JValue* get(const QString& key);
    bool contains(const QString& key) const;
    void set(const QString& key, const JValue& value);
    void setNull(const QString& key);
    void remove(const QString& key);
    QString string(const QString& key, const QString& fallback = {}) const;
    qlonglong integer(const QString& key, qlonglong fallback = 0) const;
    bool boolean(const QString& key, bool fallback = false) const;
    JValue value(const QString& key) const;
    QSharedPointer<JObject> clone() const;

    QString type() const { return string("Type"); }
};

using JObjectPtr = std::shared_ptr<JObject>;

QVector<JObjectPtr> parseJsonStream(const QString& text, QString* error = nullptr);
bool parseJsonValue(const QString& text, JValue* value, QString* error = nullptr);
QString dumpJsonObjects(const QVector<JObjectPtr>& objects, bool bom = false);
QString dumpJsonObject(const JObjectPtr& object);
QString formatJsonValue(const JValue& value, int level);
QString jsonEscape(const QString& text);

JValue jv(const QString& value);
JValue jv(const char* value);
JValue jv(bool value);
JValue jv(int value);
JValue jv(qlonglong value);
JValue jv(double value);
JValue jvNull();
