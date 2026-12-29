// Đọc giờ mở cửa và ước tính giờ cho quán chưa rõ giờ.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <string>
#include <vector>
#include "../ctdl/hash_table.h"
#include "../ctdl/restaurant.h"
#include "text_utils.h"

// ---------- Đọc giờ mở cửa ----------
// Dạng "Mo-Fr 07:00-14:00,16:00-21:00; Sa,Su 08:00-22:00", "07:00-22:00" hoặc "24/7".
// Đọc không được thì trả về Week có known = false.
class HoursParser {
public:
    static Week parse(const std::string& text) {
        std::string t = clean(text);
        Week w;
        if (t.empty()) return w;
        if (t == "24/7") {
            for (auto& d : w.days) d.push_back(TimeRange(0, 1440));
            w.known = true;
            return w;
        }
        HoursParser p(t);
        if (p.rules(w)) w.known = true;
        else w = Week();
        return w;
    }

private:
    const std::string t_;
    size_t i_;
    explicit HoursParser(const std::string& t) : t_(t), i_(0) {}

    static bool isDigit(char c) { return c >= '0' && c <= '9'; }
    static bool isLetter(char c) { return c >= 'a' && c <= 'z'; }
    static int dayIndex(const std::string& s) {
        static const char* names[] = {"mo", "tu", "we", "th", "fr", "sa", "su"};
        for (int d = 0; d < 7; ++d) if (s == names[d]) return d;
        return -1;
    }

    // Đưa các cách viết khác nhau về một dạng: "Mon - Sun 8:00 – 22:00" -> "mo-su 8:00-22:00"
    static std::string clean(std::string s) {
        if (std::count(s.begin(), s.end(), '"') > 2) return "?";
        size_t q1 = s.find('"'), q2 = q1 == std::string::npos ? q1 : s.find('"', q1 + 1);
        if (q2 != std::string::npos) {  // bỏ ghi chú trong ngoặc kép
            std::string before = trim(s.substr(0, q1));
            if (before.size() >= 4 && before.compare(before.size() - 4, 4, "open") == 0) before.resize(before.size() - 4);
            s = before + s.substr(q2 + 1);
        }
        s = replaceAll(replaceAll(s, "\xE2\x80\x93", "-"), "\xE2\x80\x94", "-");
        std::string a;
        for (char c : s) a += c >= 'A' && c <= 'Z' ? (char)(c + 32) : c == '&' ? ',' : c;
        std::string b;
        for (size_t i = 0; i < a.size();) {
            if (isLetter(a[i])) {  // tên ngày chỉ giữ 2 chữ cái đầu; bỏ "ph" (ngày lễ)
                size_t j = i;
                while (j < a.size() && isLetter(a[j])) ++j;
                std::string word = a.substr(i, j - i);
                if (dayIndex(word.substr(0, 2)) >= 0) word.resize(2);
                if (word == "ph") {
                    while (!b.empty() && b.back() == ' ') b.erase(b.size() - 1);
                    if (!b.empty() && b.back() == ',') b.erase(b.size() - 1);
                    else if (j < a.size() && a[j] == ',') ++j;
                    word.clear();
                }
                b += word;
                i = j;
            } else if (isDigit(a[i])) {  // "6h30" -> "6:30", "22h" -> "22:00"
                size_t j = i;
                while (j < a.size() && isDigit(a[j])) ++j;
                b += a.substr(i, j - i);
                if (j < a.size() && a[j] == 'h') {
                    ++j;
                    if (j < a.size() && a[j] == ':') ++j;
                    b += ':';
                    if (j + 1 < a.size() && isDigit(a[j]) && isDigit(a[j + 1])) { b += a.substr(j, 2); j += 2; }
                    else b += "00";
                }
                i = j;
            } else b += a[i++];
        }
        std::string c;  // bỏ khoảng trắng quanh dấu câu
        for (char x : b) {
            if (x == ' ' || x == '\t' || x == '\n' || x == '\r') {
                if (!c.empty() && !isMark(c.back()) && c.back() != ' ') c += ' ';
            } else {
                if (isMark(x) && !c.empty() && c.back() == ' ') c.erase(c.size() - 1);
                c += x;
            }
        }
        while (!c.empty() && c[0] == ',') c.erase(0, 1);
        while (!c.empty() && (c.back() == ',' || c.back() == ';' || c.back() == ' ')) c.erase(c.size() - 1);
        return trim(c);
    }
    static bool isMark(char c) { return c == '-' || c == ',' || c == ';' || c == ':'; }

    bool rules(Week& w) {
        bool replace = true;
        while (i_ < t_.size()) {
            std::vector<int> days;
            if (dayList(days)) skip(' ');
            else for (int d = 0; d < 7; ++d) days.push_back(d);
            std::vector<TimeRange> ranges;
            if (!word("off") && !word("closed") && !timeList(ranges)) return false;
            if (i_ < t_.size() && t_[i_] != ';' && t_[i_] != ',' && t_[i_] != ' ') return false;
            // Sau dấu ";" là luật thay thế, sau dấu "," là luật bổ sung
            for (int d : days) {
                if (replace) w.days[d] = ranges;
                else w.days[d].insert(w.days[d].end(), ranges.begin(), ranges.end());
            }
            replace = i_ < t_.size() && t_[i_] == ';';
            while (i_ < t_.size() && (t_[i_] == ';' || t_[i_] == ',' || t_[i_] == ' ')) ++i_;
        }
        return true;
    }
    bool skip(char c) {
        if (i_ < t_.size() && t_[i_] == c) { ++i_; return true; }
        return false;
    }
    bool word(const std::string& w) {
        if (t_.compare(i_, w.size(), w) != 0) return false;
        i_ += w.size();
        return true;
    }
    int day() {
        int d = i_ + 2 <= t_.size() ? dayIndex(t_.substr(i_, 2)) : -1;
        if (d >= 0) i_ += 2;
        return d;
    }
    // "mo-fr,su" -> 0 1 2 3 4 6; "fr-mo" -> 4 5 6 0
    bool dayList(std::vector<int>& out) {
        do {
            int a = day(), b = a;
            if (a < 0) return false;
            if (skip('-')) b = day();
            if (b < 0) return false;
            for (int d = a;; d = (d + 1) % 7) {
                out.push_back(d);
                if (d == b) break;
            }
        } while (i_ + 2 < t_.size() && t_[i_] == ',' && isLetter(t_[i_ + 1]) && skip(','));
        return true;
    }
    bool clock(int& minute) {
        size_t j = i_;
        int h = 0, m = 0;
        while (j < t_.size() && isDigit(t_[j]) && j - i_ < 2) h = h * 10 + (t_[j++] - '0');
        if (j == i_ || j + 2 >= t_.size() || t_[j] != ':' || !isDigit(t_[j + 1]) || !isDigit(t_[j + 2])) return false;
        m = (t_[j + 1] - '0') * 10 + (t_[j + 2] - '0');
        i_ = j + 3;
        minute = h * 60 + m;
        return true;
    }
    bool timeList(std::vector<TimeRange>& out) {
        do {
            int a, b;
            if (!clock(a) || !skip('-') || !clock(b)) return false;
            skip('+');
            if (b <= a) b += 1440;
            if (a >= 1440 || b > 2880) return false;
            out.push_back(TimeRange(a, b));
        } while (i_ + 1 < t_.size() && t_[i_] == ',' && isDigit(t_[i_ + 1]) && skip(','));
        return true;
    }
};

// Thứ và phút hiện tại theo giờ Việt Nam (UTC+7), kể cả khi máy đặt múi giờ khác
inline When vietnamTime(std::time_t utc) {
    long long s = (long long)utc + 7 * 3600;
    long long days = s / 86400;                       // 01/01/1970 là thứ Năm (3)
    return When{(int)((days + 3) % 7), (int)(s % 86400 / 60)};
}
inline When vietnamNow() { return vietnamTime(std::time(nullptr)); }

inline std::string clockText(int minute) {
    char b[24];
    std::snprintf(b, sizeof b, "%02d:%02d", minute / 60 % 24, minute % 60);
    return b;
}
inline std::string rangesText(const std::vector<TimeRange>& ranges) {
    std::string s;
    for (const auto& r : ranges) s += (s.empty() ? "" : ", ") + clockText(r.first) + "-" + clockText(r.second);
    return s;
}
// Giờ mở cửa của ngày "day" để hiển thị. Dấu "~" nghĩa là giờ ước tính.
inline std::string hoursText(const Restaurant& r, int day) {
    if (!r.week.known) return r.guess.known ? "~" + rangesText(r.guess.days[day]) : "chưa rõ giờ";
    const std::vector<TimeRange>& d = r.week.days[day];
    if (d.empty()) return "hôm nay nghỉ";
    if (d[0].first == 0 && d[0].second == 1440) return "cả ngày";
    return rangesText(d);
}

// ---------- Ước tính giờ ----------
// Giờ mở, giờ đóng = trung vị của các quán đã biết giờ: ưu tiên cùng chuỗi, không có thì cùng loại món.
class HoursEstimator {
public:
    void learn(const std::vector<Restaurant>& items) {
        groups_ = HashTable<std::vector<TimeRange>>();
        for (const Restaurant& r : items) {
            if (!r.week.known) continue;
            for (const auto& day : r.week.days) {  // lấy ngày đầu tiên có mở cửa
                if (day.empty()) continue;
                TimeRange span = day[0];
                for (const auto& x : day) {
                    span.first = (std::min)(span.first, x.first);
                    span.second = (std::max)(span.second, x.second);
                }
                for (const std::string& key : keys(r)) {
                    if (!groups_.contains(key)) groups_.put(key, std::vector<TimeRange>());
                    groups_.find(key)->push_back(span);
                }
                break;
            }
        }
    }

    Week guess(const Restaurant& r) {
        Week w;
        for (const std::string& key : keys(r)) {
            const std::vector<TimeRange>* spans = groups_.find(key);
            if (!spans || spans->size() < 2) continue;
            std::vector<int> opens, closes;
            for (const auto& s : *spans) { opens.push_back(s.first); closes.push_back(s.second); }
            int open = round30(median(opens)), close = round30(median(closes));
            // Các chi nhánh lệch nhau quá nhiều thì không đại diện được cho cả chuỗi
            size_t agree = 0;
            for (const auto& s : *spans) agree += std::abs(s.first - open) <= 60 && std::abs(s.second - close) <= 60;
            if (key.compare(0, 6, "chain:") == 0 && agree * 2 <= spans->size()) continue;
            for (auto& d : w.days) d.assign(1, TimeRange(open, close));
            w.known = true;
            return w;
        }
        return w;
    }

private:
    HashTable<std::vector<TimeRange>> groups_;

    static std::vector<std::string> keys(const Restaurant& r) {
        static const char* brands[] = {"highlands", "phuc long", "starbucks", "the coffee house", "trung nguyen", "katinat",
            "cong ca phe", "kfc", "lotteria", "jollibee", "mcdonald", "burger king", "texas chicken", "popeyes",
            "pizza hut", "domino", "pizza company", "tokyo deli", "baskin robbins"};
        std::vector<std::string> out;
        std::string name = " " + normalize(r.name) + " ";
        for (const char* b : brands) {
            if (name.find(std::string(" ") + b) == std::string::npos) continue;
            out.push_back(std::string("chain:") + b);
            break;
        }
        out.push_back("food:" + r.category);
        out.push_back("all");
        return out;
    }
    static double median(std::vector<int> a) {
        std::sort(a.begin(), a.end());
        size_t m = a.size() / 2;
        return a.size() % 2 ? a[m] : (a[m - 1] + a[m]) / 2.0;
    }
    static int round30(double x) { return (int)std::floor(x / 30 + 0.5) * 30; }
};
