// CẤU TRÚC DỮ LIỆU: CHUỖI KÝ TỰ dựng trên mảng động
// Dùng để: giữ tên quán, mã quán, thay cho std::string trong phần lõi.
#pragma once
#include "mang_dong.h"

class Text {
public:
    Text() {}
    Text(const char* s) { while (*s) a_.push_back(*s++); }
    Text(const char* s, size_t n) {
        a_.reserve(n);
        for (size_t i = 0; i < n; ++i) a_.push_back(s[i]);
    }

    size_t size() const { return a_.size(); }
    bool empty() const { return a_.empty(); }
    char operator[](size_t i) const { return a_[i]; }
    const char* data() const { return a_.data(); }

    Text& operator+=(const Text& o) {
        size_t n = o.size();
        a_.reserve(size() + n);
        for (size_t i = 0; i < n; ++i) a_.push_back(o[i]);
        return *this;
    }
    friend Text operator+(Text a, const Text& b) { a += b; return a; }

    // So sánh theo từng byte, giống thứ tự từ điển
    friend bool operator<(const Text& a, const Text& b) {
        for (size_t i = 0; i < a.size() && i < b.size(); ++i)
            if (a[i] != b[i]) return (unsigned char)a[i] < (unsigned char)b[i];
        return a.size() < b.size();
    }
    friend bool operator==(const Text& a, const Text& b) {
        if (a.size() != b.size()) return false;
        for (size_t i = 0; i < a.size(); ++i) if (a[i] != b[i]) return false;
        return true;
    }

private:
    DynamicArray<char> a_;
};

// Tách theo khoảng trắng: "pho bo" -> "pho", "bo"
inline DynamicArray<Text> splitWords(const Text& t) {
    DynamicArray<Text> out;
    for (size_t i = 0; i < t.size();) {
        size_t j = i;
        while (j < t.size() && t[j] != ' ') ++j;
        if (j > i) out.push_back(Text(t.data() + i, j - i));
        i = j + 1;
    }
    return out;
}
