#include "Json.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace rf::json {

namespace {

Value::Array const& emptyArray() {
    static Value::Array const a;
    return a;
}

Value::Object const& emptyObject() {
    static Value::Object const o;
    return o;
}

std::string const& emptyString() {
    static std::string const s;
    return s;
}

void encodeUtf8(uint32_t cp, std::string& out) {
    if (cp <= 0x7F) {
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

void dumpString(std::string const& s, std::string& out) {
    out.push_back('"');
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out.push_back(static_cast<char>(c));
                }
        }
    }
    out.push_back('"');
}

void dumpValue(Value const& v, bool pretty, int depth, std::string& out) {
    auto indent = [&](int d) {
        if (pretty) out.append(static_cast<size_t>(d) * 2, ' ');
    };
    switch (v.type()) {
        case Value::Type::Null:
            out += "null";
            break;
        case Value::Type::Bool:
            out += v.asBool() ? "true" : "false";
            break;
        case Value::Type::Number: {
            double n = v.asNumber();
            if (!std::isfinite(n)) {
                out += "0";
            } else if (n == std::floor(n) && std::fabs(n) < 9.0e15) {
                char buf[32];
                std::snprintf(buf, sizeof(buf), "%lld", static_cast<long long>(n));
                out += buf;
            } else {
                char buf[40];
                std::snprintf(buf, sizeof(buf), "%.6g", n);
                out += buf;
            }
            break;
        }
        case Value::Type::String:
            dumpString(v.asString(), out);
            break;
        case Value::Type::Array: {
            auto const& arr = v.asArray();
            if (arr.empty()) {
                out += "[]";
                break;
            }
            out.push_back('[');
            for (size_t i = 0; i < arr.size(); ++i) {
                if (i) out.push_back(',');
                if (pretty) {
                    out.push_back('\n');
                    indent(depth + 1);
                }
                dumpValue(arr[i], pretty, depth + 1, out);
            }
            if (pretty) {
                out.push_back('\n');
                indent(depth);
            }
            out.push_back(']');
            break;
        }
        case Value::Type::Object: {
            auto const& obj = v.asObject();
            if (obj.empty()) {
                out += "{}";
                break;
            }
            out.push_back('{');
            bool first = true;
            for (auto const& [key, val] : obj) {
                if (!first) out.push_back(',');
                first = false;
                if (pretty) {
                    out.push_back('\n');
                    indent(depth + 1);
                }
                dumpString(key, out);
                out += pretty ? ": " : ":";
                dumpValue(val, pretty, depth + 1, out);
            }
            if (pretty) {
                out.push_back('\n');
                indent(depth);
            }
            out.push_back('}');
            break;
        }
    }
}

struct Parser {
    std::string_view text;
    size_t pos = 0;
    std::string* error = nullptr;

    void fail(char const* msg) {
        if (error && error->empty()) {
            *error = std::string(msg) + " at offset " + std::to_string(pos);
        }
    }

    void skipWs() {
        while (pos < text.size()) {
            char c = text[pos];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                ++pos;
            } else {
                break;
            }
        }
    }

    bool literal(std::string_view lit) {
        if (text.substr(pos, lit.size()) == lit) {
            pos += lit.size();
            return true;
        }
        return false;
    }

    bool parseHex4(uint32_t& out) {
        if (pos + 4 > text.size()) return false;
        uint32_t v = 0;
        for (int i = 0; i < 4; ++i) {
            char c = text[pos + static_cast<size_t>(i)];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= static_cast<uint32_t>(c - '0');
            else if (c >= 'a' && c <= 'f') v |= static_cast<uint32_t>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') v |= static_cast<uint32_t>(c - 'A' + 10);
            else return false;
        }
        pos += 4;
        out = v;
        return true;
    }

    bool parseString(std::string& out) {
        if (pos >= text.size() || text[pos] != '"') return false;
        ++pos;
        out.clear();
        while (pos < text.size()) {
            char c = text[pos++];
            if (c == '"') return true;
            if (c == '\\') {
                if (pos >= text.size()) return false;
                char e = text[pos++];
                switch (e) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'u': {
                        uint32_t cp = 0;
                        if (!parseHex4(cp)) return false;
                        if (cp >= 0xD800 && cp <= 0xDBFF && pos + 2 <= text.size() &&
                            text[pos] == '\\' && text[pos + 1] == 'u') {
                            size_t save = pos;
                            pos += 2;
                            uint32_t low = 0;
                            if (parseHex4(low) && low >= 0xDC00 && low <= 0xDFFF) {
                                cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                            } else {
                                pos = save;
                            }
                        }
                        encodeUtf8(cp, out);
                        break;
                    }
                    default:
                        return false;
                }
            } else {
                out.push_back(c);
            }
        }
        return false;
    }

    bool parseValue(Value& out, int depth) {
        if (depth > 64) {
            fail("nesting too deep");
            return false;
        }
        skipWs();
        if (pos >= text.size()) {
            fail("unexpected end");
            return false;
        }
        char c = text[pos];
        if (c == '{') {
            ++pos;
            out = Value::object();
            skipWs();
            if (pos < text.size() && text[pos] == '}') {
                ++pos;
                return true;
            }
            while (true) {
                skipWs();
                std::string key;
                if (!parseString(key)) {
                    fail("expected key");
                    return false;
                }
                skipWs();
                if (pos >= text.size() || text[pos] != ':') {
                    fail("expected ':'");
                    return false;
                }
                ++pos;
                Value child;
                if (!parseValue(child, depth + 1)) return false;
                out[key] = std::move(child);
                skipWs();
                if (pos >= text.size()) {
                    fail("unterminated object");
                    return false;
                }
                if (text[pos] == ',') {
                    ++pos;
                    continue;
                }
                if (text[pos] == '}') {
                    ++pos;
                    return true;
                }
                fail("expected ',' or '}'");
                return false;
            }
        }
        if (c == '[') {
            ++pos;
            out = Value::array();
            skipWs();
            if (pos < text.size() && text[pos] == ']') {
                ++pos;
                return true;
            }
            while (true) {
                Value child;
                if (!parseValue(child, depth + 1)) return false;
                out.push(std::move(child));
                skipWs();
                if (pos >= text.size()) {
                    fail("unterminated array");
                    return false;
                }
                if (text[pos] == ',') {
                    ++pos;
                    continue;
                }
                if (text[pos] == ']') {
                    ++pos;
                    return true;
                }
                fail("expected ',' or ']'");
                return false;
            }
        }
        if (c == '"') {
            std::string s;
            if (!parseString(s)) {
                fail("bad string");
                return false;
            }
            out = Value(std::move(s));
            return true;
        }
        if (literal("true")) {
            out = Value(true);
            return true;
        }
        if (literal("false")) {
            out = Value(false);
            return true;
        }
        if (literal("null")) {
            out = Value();
            return true;
        }
        if (c == '-' || (c >= '0' && c <= '9')) {
            size_t start = pos;
            if (text[pos] == '-') ++pos;
            while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') ++pos;
            if (pos < text.size() && text[pos] == '.') {
                ++pos;
                while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') ++pos;
            }
            if (pos < text.size() && (text[pos] == 'e' || text[pos] == 'E')) {
                ++pos;
                if (pos < text.size() && (text[pos] == '+' || text[pos] == '-')) ++pos;
                while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') ++pos;
            }
            std::string num(text.substr(start, pos - start));
            char* end = nullptr;
            double v = std::strtod(num.c_str(), &end);
            if (end == num.c_str() || *end != '\0') {
                fail("bad number");
                return false;
            }
            out = Value(v);
            return true;
        }
        fail("unexpected character");
        return false;
    }
};

} // namespace

Value Value::array() {
    Value v;
    v.m_data = Array{};
    return v;
}

Value Value::object() {
    Value v;
    v.m_data = Object{};
    return v;
}

Value::Type Value::type() const {
    return static_cast<Type>(m_data.index());
}

bool Value::asBool(bool def) const {
    if (auto p = std::get_if<bool>(&m_data)) return *p;
    return def;
}

double Value::asNumber(double def) const {
    if (auto p = std::get_if<double>(&m_data)) return *p;
    return def;
}

int64_t Value::asInt(int64_t def) const {
    if (auto p = std::get_if<double>(&m_data)) return static_cast<int64_t>(*p);
    if (auto b = std::get_if<bool>(&m_data)) return *b ? 1 : 0;
    return def;
}

std::string const& Value::asString() const {
    if (auto p = std::get_if<std::string>(&m_data)) return *p;
    return emptyString();
}

Value::Array const& Value::asArray() const {
    if (auto p = std::get_if<Array>(&m_data)) return *p;
    return emptyArray();
}

Value::Object const& Value::asObject() const {
    if (auto p = std::get_if<Object>(&m_data)) return *p;
    return emptyObject();
}

Value const* Value::get(std::string_view key) const {
    if (auto p = std::get_if<Object>(&m_data)) {
        auto it = p->find(std::string(key));
        if (it != p->end()) return &it->second;
    }
    return nullptr;
}

Value& Value::operator[](std::string const& key) {
    if (!isObject()) m_data = Object{};
    return std::get<Object>(m_data)[key];
}

void Value::push(Value v) {
    if (!isArray()) m_data = Array{};
    std::get<Array>(m_data).push_back(std::move(v));
}

std::string dump(Value const& value, bool pretty) {
    std::string out;
    dumpValue(value, pretty, 0, out);
    return out;
}

bool parse(std::string_view text, Value& out, std::string* error) {
    if (error) error->clear();
    // tolerate UTF-8 BOM
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF) {
        text.remove_prefix(3);
    }
    Parser p{text, 0, error};
    Value v;
    if (!p.parseValue(v, 0)) return false;
    p.skipWs();
    if (p.pos != text.size()) {
        p.fail("trailing data");
        return false;
    }
    out = std::move(v);
    return true;
}

} // namespace rf::json
