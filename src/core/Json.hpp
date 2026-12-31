#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace rf::json {

/// Small self-contained JSON value used for RUNFLOW's data files.
/// It keeps the core independent from Geode so the data layer can be unit tested.
class Value {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };
    using Array = std::vector<Value>;
    using Object = std::map<std::string, Value>;

    Value() = default;
    Value(std::nullptr_t) {}
    Value(bool b) : m_data(b) {}
    Value(int v) : m_data(static_cast<double>(v)) {}
    Value(int64_t v) : m_data(static_cast<double>(v)) {}
    Value(double v) : m_data(v) {}
    Value(char const* s) : m_data(std::string(s)) {}
    Value(std::string s) : m_data(std::move(s)) {}

    static Value array();
    static Value object();

    Type type() const;
    bool isNull() const { return type() == Type::Null; }
    bool isBool() const { return type() == Type::Bool; }
    bool isNumber() const { return type() == Type::Number; }
    bool isString() const { return type() == Type::String; }
    bool isArray() const { return type() == Type::Array; }
    bool isObject() const { return type() == Type::Object; }

    bool asBool(bool def = false) const;
    double asNumber(double def = 0.0) const;
    int64_t asInt(int64_t def = 0) const;
    std::string const& asString() const;
    Array const& asArray() const;
    Object const& asObject() const;

    Value const* get(std::string_view key) const;
    Value& operator[](std::string const& key);
    void push(Value v);

private:
    std::variant<std::monostate, bool, double, std::string, Array, Object> m_data;
};

std::string dump(Value const& value, bool pretty = false);
bool parse(std::string_view text, Value& out, std::string* error = nullptr);

} // namespace rf::json
