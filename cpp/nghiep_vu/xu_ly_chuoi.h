// Xử lý chuỗi tiếng Việt (UTF-8): viết thường, bỏ dấu, tách ký tự.
#pragma once
#include <map>
#include <string>
#include <vector>
#include "../ctdl/chuoi.h"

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

inline Text toText(const std::string& s) { return Text(s.data(), s.size()); }
