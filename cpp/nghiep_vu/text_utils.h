// Chuẩn hóa chuỗi tiếng Việt (UTF-8) và đo độ tương đồng tên quán.
#pragma once
#include <algorithm>
#include <map>
#include <sstream>
#include <string>
#include <vector>

// Tách chuỗi UTF-8 thành từng ký tự (mỗi phần tử là 1-4 byte)
inline std::vector<std::string> utf8Chars(const std::string& s) {
    std::vector<std::string> out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (((unsigned char)s[i] & 0xC0) == 0x80 && !out.empty()) out.back() += s[i];
        else out.push_back(std::string(1, s[i]));
    }
    return out;
}

inline const std::map<std::string, char>& accentMap() {
    static std::map<std::string, char> m;
    if (m.empty()) {
        const char* groups[][2] = {
            {"a", "àáảãạăằắẳẵặâầấẩẫậÀÁẢÃẠĂẰẮẲẴẶÂẦẤẨẪẬāäĀÄ"},
            {"e", "èéẻẽẹêềếểễệÈÉẺẼẸÊỀẾỂỄỆ"},
            {"i", "ìíỉĩịÌÍỈĨỊïÏ"},
            {"o", "òóỏõọôồốổỗộơờớởỡợÒÓỎÕỌÔỒỐỔỖỘƠỜỚỞỠỢ"},
            {"u", "ùúủũụưừứửữựÙÚỦŨỤƯỪỨỬỮỰûüÛÜ"},
            {"y", "ỳýỷỹỵỲÝỶỸỴ"},
            {"d", "đĐ"}};
        for (auto& g : groups)
            for (const auto& c : utf8Chars(g[1])) m[c] = g[0][0];
    }
    return m;
}

// Viết thường, giữ nguyên dấu: "PHỞ Ớt" -> "phở ớt"
inline std::string lowerText(const std::string& s) {
    static std::map<std::string, std::string> m;
    if (m.empty()) {
        std::vector<std::string> up = utf8Chars("ÀÁẢÃẠĂẰẮẲẴẶÂẦẤẨẪẬÈÉẺẼẸÊỀẾỂỄỆÌÍỈĨỊÒÓỎÕỌÔỒỐỔỖỘƠỜỚỞỠỢÙÚỦŨỤƯỪỨỬỮỰỲÝỶỸỴĐ");
        std::vector<std::string> lo = utf8Chars("àáảãạăằắẳẵặâầấẩẫậèéẻẽẹêềếểễệìíỉĩịòóỏõọôồốổỗộơờớởỡợùúủũụưừứửữựỳýỷỹỵđ");
        for (size_t i = 0; i < up.size(); ++i) m[up[i]] = lo[i];
    }
    std::string out;
    for (const auto& c : utf8Chars(s)) {
        if (c.size() == 1 && c[0] >= 'A' && c[0] <= 'Z') out += (char)(c[0] + 32);
        else {
            auto it = m.find(c);
            out += it == m.end() ? c : it->second;
        }
    }
    return out;
}
inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}
inline std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (size_t i = 0; (i = s.find(from, i)) != std::string::npos; i += to.size()) s.replace(i, from.size(), to);
    return s;
}

// Bỏ dấu, viết thường, bỏ ký tự đặc biệt: "Phở Bò!" -> "pho bo"
inline std::string normalize(const std::string& text) {
    std::string out;
    for (const auto& c : utf8Chars(text)) {
        char x = ' ';
        if (c.size() == 1) {
            char a = c[0];
            if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
            if ((a >= 'a' && a <= 'z') || (a >= '0' && a <= '9')) x = a;
        } else {
            // Dấu thanh rời (U+0300 - U+036F) của chữ dựng sẵn dạng tổ hợp: bỏ qua
            unsigned char b0 = c[0], b1 = c[1];
            if (b0 == 0xCC || (b0 == 0xCD && b1 < 0xB0)) continue;
            auto it = accentMap().find(c);
            if (it != accentMap().end()) x = it->second;
        }
        if (x != ' ') out += x;
        else if (!out.empty() && out.back() != ' ') out += ' ';
    }
    if (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

// Khoảng cách Levenshtein bằng quy hoạch động. O(|a| * |b|).
inline int editDistance(const std::string& a, const std::string& b) {
    std::vector<int> prev(b.size() + 1), cur(b.size() + 1);
    for (size_t j = 0; j <= b.size(); ++j) prev[j] = (int)j;
    for (size_t i = 1; i <= a.size(); ++i) {
        cur[0] = (int)i;
        for (size_t j = 1; j <= b.size(); ++j)
            cur[j] = (std::min)((std::min)(prev[j], cur[j - 1]) + 1, prev[j - 1] + (a[i - 1] != b[j - 1]));
        prev.swap(cur);
    }
    return prev[b.size()];
}

inline std::vector<std::string> nameWords(const std::string& name) {
    std::istringstream in(normalize(name));
    std::vector<std::string> w;
    std::string x;
    while (in >> x) w.push_back(x);
    // Bỏ từ chung ở đầu: "Quán Phở Bò" -> pho, bo
    if (w.size() > 1 && (w[0] == "quan" || w[0] == "tiem")) w.erase(w.begin());
    return w;
}

// Độ tương đồng 0..1: hệ số Dice trên các từ, từ dài được sai lệch 1 ký tự.
// So theo từ (không theo ký tự) để "Quán Cơm A" và "Quán Cơm B" không bị gộp.
inline double nameSimilarity(const std::string& n1, const std::string& n2) {
    std::vector<std::string> a = nameWords(n1), rest = nameWords(n2);
    if (a.empty() || rest.empty()) return 0;
    size_t na = a.size(), nb = rest.size(), common = 0;
    for (const auto& w : a) {
        for (size_t i = 0; i < rest.size(); ++i) {
            bool same = w == rest[i] ||
                ((std::min)(w.size(), rest[i].size()) >= 4 && editDistance(w, rest[i]) <= 1);
            if (same) {
                ++common;
                rest.erase(rest.begin() + i);
                break;
            }
        }
    }
    // Tên này nằm trọn trong tên kia: "Cơm Tấm Cô Ba" ~ "Cơm Tấm Cô Ba - Thủ Đức"
    size_t shorter = (std::min)(na, nb);
    if (common == shorter && shorter >= 3) return na == nb ? 1.0 : 0.95;
    return 2.0 * common / (na + nb);
}
