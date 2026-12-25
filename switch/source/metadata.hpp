#pragma once
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace nova {
// Small read-only JSON reader for launcher metadata. Limits nesting and input size.
struct Json {
    enum Kind { Null, String, Number, Object, Array, Boolean } kind = Null;
    std::string value;
    std::map<std::string, Json> fields;
    std::vector<Json> items;
    const Json* get(const std::string& key) const {
        auto it = fields.find(key);
        return kind == Object && it != fields.end() ? &it->second : nullptr;
    }
};
class Parser {
    const std::string& s;
    size_t p = 0;
    [[noreturn]] void fail() const { throw std::runtime_error("Invalid JSON at byte " + std::to_string(p)); }
    void space() { while (p < s.size() && std::isspace(static_cast<unsigned char>(s[p]))) ++p; }
    bool take(char c) { space(); if (p < s.size() && s[p] == c) { ++p; return true; } return false; }
    unsigned hex4() {
        unsigned n = 0;
        for (int i = 0; i < 4; ++i) {
            if (p >= s.size()) fail();
            char c = s[p++];
            unsigned v;
            if (c >= '0' && c <= '9') v = c - '0';
            else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
            else fail();
            n = (n << 4) | v;
        }
        return n;
    }
    void utf8(std::string& out, unsigned n) {
        if (n < 0x80) out += char(n);
        else if (n < 0x800) { out += char(0xc0 | n >> 6); out += char(0x80 | (n & 63)); }
        else if (n < 0x10000) { out += char(0xe0 | n >> 12); out += char(0x80 | ((n >> 6) & 63)); out += char(0x80 | (n & 63)); }
        else { out += char(0xf0 | n >> 18); out += char(0x80 | ((n >> 12) & 63)); out += char(0x80 | ((n >> 6) & 63)); out += char(0x80 | (n & 63)); }
    }
    std::string string() {
        if (!take('"')) fail();
        std::string out;
        while (p < s.size()) {
            unsigned char c = s[p++];
            if (c == '"') return out;
            if (c < 32) fail();
            if (c != '\\') { out += char(c); continue; }
            if (p >= s.size()) fail();
            char e = s[p++];
            switch (e) {
                case '"': case '\\': case '/': out += e; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u': {
                    unsigned n = hex4();
                    if (n >= 0xd800 && n <= 0xdbff) {
                        if (p + 2 > s.size() || s[p] != '\\' || s[p+1] != 'u') fail();
                        p += 2;
                        unsigned low = hex4();
                        if (low < 0xdc00 || low > 0xdfff) fail();
                        n = 0x10000 + ((n - 0xd800) << 10) + low - 0xdc00;
                    } else if (n >= 0xdc00 && n <= 0xdfff) fail();
                    utf8(out, n); break;
                }
                default: fail();
            }
        }
        fail();
    }
    Json value(unsigned depth) {
        if (depth > 64) fail();
        space();
        if (p >= s.size()) fail();
        Json j;
        if (s[p] == '"') { j.kind = Json::String; j.value = string(); }
        else if (take('{')) {
            j.kind = Json::Object;
            if (!take('}')) {
                do {
                    auto key = string();
                    if (!take(':')) fail();
                    if (!j.fields.emplace(key, value(depth + 1)).second) fail();
                } while (take(','));
                if (!take('}')) fail();
            }
        } else if (take('[')) {
            j.kind = Json::Array;
            if (!take(']')) {
                do { j.items.push_back(value(depth + 1)); } while (take(','));
                if (!take(']')) fail();
            }
        } else {
            size_t start = p;
            for (const std::string literal : {"true", "false", "null"}) {
                if (s.compare(p, literal.size(), literal) == 0) {
                    p += literal.size(); j.kind = literal == "null" ? Json::Null : Json::Boolean;
                    return j;
                }
            }
            if (s[p] == '-') ++p;
            if (p >= s.size() || !std::isdigit(static_cast<unsigned char>(s[p]))) fail();
            if (s[p] == '0') ++p;
            else while (p < s.size() && std::isdigit(static_cast<unsigned char>(s[p]))) ++p;
            if (p < s.size() && s[p] == '.') {
                ++p;
                if (p >= s.size() || !std::isdigit(static_cast<unsigned char>(s[p]))) fail();
                while (p < s.size() && std::isdigit(static_cast<unsigned char>(s[p]))) ++p;
            }
            if (p < s.size() && (s[p] == 'e' || s[p] == 'E')) {
                ++p;
                if (p < s.size() && (s[p] == '+' || s[p] == '-')) ++p;
                if (p >= s.size() || !std::isdigit(static_cast<unsigned char>(s[p]))) fail();
                while (p < s.size() && std::isdigit(static_cast<unsigned char>(s[p]))) ++p;
            }
            j.kind = Json::Number; j.value = s.substr(start, p - start);
        }
        return j;
    }
public:
    explicit Parser(const std::string& input) : s(input) {}
    Json parse() { auto j = value(0); space(); if (p != s.size()) fail(); return j; }
};
inline Json read_json(const std::filesystem::path& path) {
    constexpr size_t limit = 16 * 1024 * 1024;
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) throw std::runtime_error("Cannot open metadata");
    auto length = in.tellg();
    if (length < 0 || static_cast<uint64_t>(length) > limit) throw std::runtime_error("Metadata too large");
    std::string data(static_cast<size_t>(length), '\0');
    in.seekg(0);
    if (!in.read(data.data(), data.size())) throw std::runtime_error("Cannot read metadata");
    return Parser(data).parse();
}
inline std::string string_field(const Json& j, const std::string& key) {
    auto v = j.get(key);
    if (!v || v->kind != Json::String || v->value.empty()) throw std::runtime_error("Missing string: " + key);
    return v->value;
}
inline int major_field(const Json& j, const std::string& key) {
    auto v = j.get(key);
    if (!v || v->kind != Json::Number || v->value.size() > 2 || v->value.empty())
        throw std::runtime_error("Missing Java major version");
    int n = 0;
    for (char c : v->value) {
        if (c < '0' || c > '9') throw std::runtime_error("Invalid Java major version");
        n = n * 10 + c - '0';
    }
    if (n < 8 || n > 99) throw std::runtime_error("Unsupported Java major version");
    return n;
}
struct Version {
    std::string id;
    int java_major;
    bool legacy_default;
};
inline Version version_from(const Json& j) {
    auto id = string_field(j, "id");
    auto java = j.get("javaVersion");
    // Older official version manifests omit javaVersion and target Java 8.
    if (!java) return {id, 8, true};
    return {id, major_field(*java, "majorVersion"), false};
}
struct Runtime {
    std::string id, abi;
    int major;
};
inline Runtime runtime_from(const Json& j) {
    return {string_field(j, "id"), string_field(j, "abi"), major_field(j, "majorVersion")};
}
inline const Runtime* select_runtime(const std::vector<Runtime>& runtimes, int major) {
    for (const auto& r : runtimes)
        if (r.abi == "switch-aarch64" && r.major == major) return &r;
    return nullptr;
}
} // namespace nova
