// Bộ đọc/ghi JSON nhỏ gọn, tự cài đặt (phân tích đệ quy đi xuống).
#pragma once
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

class Json {
public:
    enum Type { Null, Bool, Number, String, Array, Object };
    Type type = Null;
    bool boolean = false;
    double number = 0;
    std::string str;
    std::vector<Json> items;                              // Array
    std::vector<std::pair<std::string, Json>> fields;     // Object

    Json() {}
    Json(double x) : type(Number), number(x) {}
    Json(int x) : type(Number), number(x) {}
    Json(const std::string& s) : type(String), str(s) {}
    Json(const char* s) : type(String), str(s) {}
    static Json array() { Json j; j.type = Array; return j; }
    static Json object() { Json j; j.type = Object; return j; }

    Json& set(const std::string& key, const Json& v) {
        fields.push_back(std::make_pair(key, v));
        return *this;
    }

    const Json* find(const std::string& key) const {
        for (const auto& f : fields) if (f.first == key) return &f.second;
        return nullptr;
    }
    const Json& at(const std::string& key) const {
        if (const Json* j = find(key)) return *j;
        throw std::runtime_error("thiếu trường \"" + key + "\"");
    }
    const Json& at(size_t i) const {
        if (type != Array || i >= items.size()) throw std::runtime_error("thiếu phần tử mảng");
        return items[i];
    }
    double num() const {
        if (type != Number) throw std::runtime_error("cần một số");
        return number;
    }
    // Chuỗi; số nguyên (ví dụ mã quán) cũng được chấp nhận
    std::string text() const {
        if (type == String) return str;
        if (type == Number) return numberText(number);
        throw std::runtime_error("cần một chuỗi");
    }

    // ---------- Ghi ----------
    std::string dump() const {
        std::string s;
        switch (type) {
            case Null: return "null";
            case Bool: return boolean ? "true" : "false";
            case Number: return numberText(number);
            case String: return quote(str);
            case Array:
                for (const auto& x : items) s += (s.empty() ? "" : ",\n") + x.dump();
                return "[" + s + "]";
            default:
                for (const auto& f : fields)
                    s += (s.empty() ? "" : ", ") + quote(f.first) + ": " + f.second.dump();
                return "{" + s + "}";
        }
    }

    static std::string numberText(double x) {
        char buf[40];
        std::snprintf(buf, sizeof buf, "%.15g", x);
        return buf;
    }

    static std::string quote(const std::string& s) {
        std::string out = "\"";
        for (unsigned char c : s) {
            if (c == '"' || c == '\\') { out += '\\'; out += (char)c; }
            else if (c < 0x20) {
                char buf[8];
                std::snprintf(buf, sizeof buf, "\\u%04x", c);
                out += buf;
            } else out += (char)c;
        }
        return out + "\"";
    }

    // ---------- Đọc ----------
    static Json parse(const std::string& text) {
        Parser p(text);
        return p.run();
    }
    static Json load(const std::string& path) {
        std::ifstream f(path.c_str(), std::ios::binary);
        if (!f) throw std::runtime_error("không mở được tệp " + path);
        std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        return parse(s);
    }

private:
    struct Parser {
        const std::string& s;
        size_t i;
        explicit Parser(const std::string& t) : s(t), i(0) {
            if (s.compare(0, 3, "\xEF\xBB\xBF") == 0) i = 3;  // bỏ BOM nếu có
        }

        Json run() {
            Json j = value(0);
            space();
            if (i != s.size()) fail("thừa ký tự");
            return j;
        }
        void fail(const std::string& why) {
            throw std::runtime_error("JSON lỗi tại vị trí " + std::to_string(i) + ": " + why);
        }
        void space() {
            while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t')) ++i;
        }
        bool eat(char c) {
            space();
            if (i < s.size() && s[i] == c) { ++i; return true; }
            return false;
        }
        void need(char c) { if (!eat(c)) fail(std::string("cần ký tự ") + c); }

        Json value(int depth) {
            if (depth > 100) fail("lồng quá sâu");
            space();
            if (i >= s.size()) fail("thiếu dữ liệu");
            Json j;
            if (eat('{')) {
                j.type = Object;
                if (eat('}')) return j;
                do {
                    space();
                    std::string key = string();
                    need(':');
                    j.set(key, value(depth + 1));
                } while (eat(','));
                need('}');
            } else if (eat('[')) {
                j.type = Array;
                if (eat(']')) return j;
                do j.items.push_back(value(depth + 1)); while (eat(','));
                need(']');
            } else if (s[i] == '"') {
                j = Json(string());
            } else if (s.compare(i, 4, "null") == 0) {
                i += 4;
            } else if (s.compare(i, 4, "true") == 0) {
                i += 4; j.type = Bool; j.boolean = true;
            } else if (s.compare(i, 5, "false") == 0) {
                i += 5; j.type = Bool;
            } else {
                size_t start = i;
                while (i < s.size() && std::string("+-.eE0123456789").find(s[i]) != std::string::npos) ++i;
                std::string t = s.substr(start, i - start);
                char* end = nullptr;
                double x = std::strtod(t.c_str(), &end);
                if (t.empty() || *end) fail("số không hợp lệ");
                j = Json(x);
            }
            return j;
        }

        unsigned hex4() {
            if (i + 4 > s.size()) fail("mã \\u không hợp lệ");
            std::string h = s.substr(i, 4);
            if (h.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos) fail("mã \\u không hợp lệ");
            i += 4;
            return (unsigned)std::strtoul(h.c_str(), nullptr, 16);
        }
        static void utf8(std::string& out, unsigned c) {
            if (c < 0x80) out += (char)c;
            else if (c < 0x800) { out += (char)(0xC0 | c >> 6); out += (char)(0x80 | (c & 63)); }
            else if (c < 0x10000) {
                out += (char)(0xE0 | c >> 12); out += (char)(0x80 | (c >> 6 & 63)); out += (char)(0x80 | (c & 63));
            } else {
                out += (char)(0xF0 | c >> 18); out += (char)(0x80 | (c >> 12 & 63));
                out += (char)(0x80 | (c >> 6 & 63)); out += (char)(0x80 | (c & 63));
            }
        }
        std::string string() {
            if (i >= s.size() || s[i] != '"') fail("cần chuỗi");
            ++i;
            std::string out;
            while (true) {
                if (i >= s.size()) fail("chuỗi chưa đóng");
                char c = s[i++];
                if (c == '"') return out;
                if (c != '\\') { out += c; continue; }
                if (i >= s.size()) fail("chuỗi chưa đóng");
                c = s[i++];
                switch (c) {
                    case 'n': out += '\n'; break;
                    case 't': out += '\t'; break;
                    case 'r': out += '\r'; break;
                    case 'b': out += '\b'; break;
                    case 'f': out += '\f'; break;
                    case 'u': {
                        unsigned u = hex4();
                        if (u >= 0xD800 && u < 0xDC00 && s.compare(i, 2, "\\u") == 0) {
                            i += 2;
                            u = 0x10000 + ((u - 0xD800) << 10) + (hex4() - 0xDC00);
                        }
                        utf8(out, u);
                        break;
                    }
                    default: out += c;
                }
            }
        }
    };
};

// Ghi ra tệp tạm rồi thay thế, tránh hỏng dữ liệu nếu bị ngắt giữa chừng.
inline void saveText(const std::string& path, const std::string& text) {
    std::string tmp = path + ".tmp";
    {
        std::ofstream f(tmp.c_str(), std::ios::binary);
        f << text;
        f.close();
        if (!f) throw std::runtime_error("Không ghi được tệp " + path);
    }
    std::remove(path.c_str());
    if (std::rename(tmp.c_str(), path.c_str()) != 0)
        throw std::runtime_error("Không ghi được tệp " + path + " (có thể đang được mở)");
}
