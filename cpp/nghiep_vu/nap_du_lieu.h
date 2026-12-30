// Nạp dữ liệu nhiều nguồn: đọc tệp, chuẩn hóa, phân loại món, khử trùng lặp.
#pragma once
#include <cmath>
#include <exception>
#include <fstream>
#include <string>
#include <utility>
#include <vector>
#include "doc_ghi_json.h"
#include "doc_gio.h"
#include "khu_trung.h"
#include "quan_an.h"
#include "xu_ly_chuoi.h"

inline double round1(double x) { return std::floor(x * 10 + 0.5) / 10; }

// ---------- Phân loại món ----------
// Thay dấu câu bằng khoảng trắng, thêm khoảng trắng hai đầu để so trọn từ
inline std::string spacedWords(const std::string& text) {
    std::string t = replaceAll(replaceAll(replaceAll(lowerText(text), "–", " "), "“", " "), "”", " "), out = " ";
    for (char c : t) {
        if (std::string("_;,./()-|&\" \t").find(c) == std::string::npos) out += c;
        else if (out.back() != ' ') out += ' ';
    }
    return out.back() == ' ' ? out : out + " ";
}

// Nhận loại món từ tên quán hoặc mô tả. Trả về số thứ tự loại món, hoặc -1 nếu không nhận ra.
inline int mapCategory(const std::string& raw) {
    typedef std::pair<const char*, std::vector<const char*>> Rule;
    static const std::vector<Rule> rules = {  // xét theo thứ tự từ trên xuống
        {"Khác", {"căn tin", "căng tin", "canteen", "nhà ăn", "cháo"}},
        {"Món chay", {"chay", "vegetarian", "vegan", "plant-based"}},
        {"Đồ uống", {"trà sữa", "trà chanh", "trà đào", "tiệm trà", "cà phê", "cafe", "café", "coffee", "coffee shop", "đồ uống",
                     "drink", "tea", "bubble tea", "juice", "smoothie", "sinh tố", "nước ép"}},
        {"Fastfood", {"fastfood", "fast food", "gà rán", "burger", "hamburger", "pizza", "pizzeria", "kfc", "lotteria", "jollibee",
                      "mcdonald's", "popeyes", "sandwich", "fried chicken", "chicken"}},
        {"Ăn vặt/Bánh", {"bánh mì"}},
        {"Bún/Phở", {"bún", "phở", "mì", "miến", "hủ tiếu", "hủ tíu", "bánh canh", "noodle", "noodles"}},
        {"Lẩu/Nướng", {"kichi", "shabu", "gogi", "lẩu", "nướng", "hot pot", "hotpot", "barbecue", "bbq", "grill"}},
        {"Hải sản", {"hải sản", "ốc", "cua", "ghẹ", "seafood", "fish"}},
        {"Cơm", {"cơm", "rice"}},
        {"Món nước ngoài", {"thaiexpress", "kimbap", "ippudo", "dim sum", "dimsum", "seoul", "daegu", "japanese", "sushi", "ramen",
                            "korean", "chinese", "cantonese", "taiwanese", "thai", "indian", "italian", "pasta", "french", "american",
                            "mexican", "western", "german", "mediterranean", "international", "steak", "steak house", "beef bowl", "bistro"}},
        {"Ăn vặt/Bánh", {"ăn vặt", "snack", "bánh", "chè", "kem", "bakery", "cake", "dessert", "ice cream", "dairy queen",
                         "baskin robbins", "swensen's", "crepe", "pancake"}}};
    std::string text = spacedWords(raw), flat = " " + normalize(text) + " ", ascii;
    for (char c : text) {
        bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
        if (ok) ascii += c;
        else if (!ascii.empty() && ascii.back() != ' ') ascii += ' ';
    }
    // Tên có dấu thì so có dấu, để "Phố" không bị hiểu thành "Phở"
    bool plain = normalize(text) == trim(ascii);
    for (const Rule& rule : rules) {
        for (const char* w : rule.second) {
            std::string n = normalize(w);
            bool found = text.find(spacedWords(w)) != std::string::npos ||
                (plain && n != "mi" && n != "che" && n != "oc" && flat.find(" " + n + " ") != std::string::npos);
            if (found) return categoryIndex(rule.first);
        }
    }
    return -1;
}

// "30.000đ - 55.000đ" -> (30000, 55000); không có số thì (0, 0)
inline std::pair<int, int> parsePrice(const std::string& text) {
    std::vector<int> nums;
    std::string digits;
    for (size_t i = 0; i <= text.size(); ++i) {
        char c = i < text.size() ? text[i] : ' ';
        if (c >= '0' && c <= '9') digits += c;
        else if ((c == '.' || c == ',') && !digits.empty()) continue;  // dấu ngăn hàng nghìn
        else if (!digits.empty()) {
            if (digits.size() > 9) throw std::runtime_error("giá quá lớn");
            nums.push_back(std::stoi(digits));
            digits.clear();
        }
    }
    if (nums.empty()) return std::make_pair(0, 0);
    return std::make_pair(*std::min_element(nums.begin(), nums.end()),
                          *std::max_element(nums.begin(), nums.end()));
}

// ---------- Bộ nạp ----------
class MultiSourceLoader {
public:
    std::vector<std::pair<std::string, int>> stats;
    std::vector<std::string> errors;

    // Đọc quan_osm.json (quán có thật từ OpenStreetMap), bổ sung giờ từ gio_bo_sung.json.
    // Nếu nhóm tự thu thập hợp lệ dữ liệu GrabFood, ShopeeFood, Google Maps thì đặt thêm
    // grab_data.json, shopeefood_data.json, gmaps_data.json vào cùng thư mục, chương trình sẽ gộp.
    std::vector<Restaurant> loadAll(const std::string& dir) {
        stats.clear();
        errors.clear();
        loadExtraHours(dir + "/gio_bo_sung.json");
        std::vector<Restaurant> records;
        loadFile(dir + "/quan_osm.json", "OpenStreetMap", fromOsm, records, true);
        loadFile(dir + "/grab_data.json", "GrabFood", fromGrab, records, false);
        loadFile(dir + "/shopeefood_data.json", "ShopeeFood", fromShopee, records, false);
        loadFile(dir + "/gmaps_data.json", "Google Maps", fromGmaps, records, false);
        std::vector<Restaurant> merged = deduplicate(records);
        stats.push_back(std::make_pair("Sau khử trùng", (int)merged.size()));
        return merged;
    }

    // Gộp các bản ghi của cùng một quán thành một, giữ lại thông tin đầy đủ nhất
    static std::vector<Restaurant> deduplicate(const std::vector<Restaurant>& records) {
        DuplicateFinder finder;
        std::vector<Restaurant> result;
        std::vector<std::pair<double, int>> scores;  // tổng điểm và số nguồn có chấm điểm của từng quán
        for (const Restaurant& r : records) {
            size_t i = (size_t)finder.put(r.lat, r.lon, r.platforms, toText(normalize(r.name)));
            bool isNew = i == result.size();
            if (isNew) {
                result.push_back(r);
                scores.push_back(std::make_pair(0.0, 0));
            }
            Restaurant& m = result[i];
            if (r.hasRating()) {
                scores[i].first += r.rating;
                ++scores[i].second;
            }
            if (isNew) continue;
            if (r.hasRating()) m.rating = round1(scores[i].first / scores[i].second);
            m.platforms |= r.platforms;
            if (m.category == categoryIndex("Khác")) m.category = r.category;
            if (m.hours.empty()) { m.hours = r.hours; m.hoursSrc = r.hoursSrc; m.week = r.week; }
            if (m.addr.empty()) m.addr = r.addr;
            if (r.priceMax > 0) {
                m.priceMin = m.priceMax == 0 ? r.priceMin : (std::min)(m.priceMin, r.priceMin);
                m.priceMax = (std::max)(m.priceMax, r.priceMax);
            }
        }
        return result;
    }

private:
    typedef Restaurant (*Converter)(const Json&);
    HashTable<Text, std::pair<std::string, std::string>> extra_;  // mã quán -> (giờ, nguồn)

    // Các mục phải loại dù OpenStreetMap vẫn còn ghi
    static bool excluded(const Restaurant& r) {
        // Chuỗi đã ngừng hoạt động: Hot & Cold từ 30/6/2025 (Tuổi Trẻ News),
        // Món Huế từ tháng 10/2019 (PLO), Gloria Jean's từ 2017 (Znews)
        std::string n = normalize(r.name);
        if (n == "tra sua hot cold" || n == "nha hang mon hue" || n == "gloria jean s") return true;
        // "Bếp" và "Phòng khách": hai phòng cách nhau 4 m trong cùng một nhà; hai quán nội bộ trong nhà máy Intel
        return r.id == "w1360561899" || r.id == "w1360561900" || r.id == "n12288952801" || r.id == "n12288965701";
    }

    void loadExtraHours(const std::string& path) {
        extra_.clear();
        if (!std::ifstream(path.c_str())) return;
        try {
            Json rows = Json::load(path);
            for (const Json& o : rows.items)
                extra_.put(toText(o.at("id").text()), std::make_pair(o.at("gio").text(), o.at("nguon").text()));
        } catch (const std::exception& e) {
            errors.push_back(path + ": " + e.what());
        }
    }

    void loadFile(const std::string& path, const std::string& source, Converter convert,
                  std::vector<Restaurant>& out, bool required) {
        if (!required && !std::ifstream(path.c_str())) return;
        int count = 0;
        try {
            Json rows = Json::load(path);
            for (size_t i = 0; i < rows.items.size(); ++i) {
                try {
                    Restaurant r = convert(rows.items[i]);
                    r.week = HoursParser::parse(r.hours);
                    std::pair<std::string, std::string>* more = extra_.find(toText(r.id));
                    if (!r.week.known && more) {
                        r.hours = more->first;
                        r.hoursSrc = more->second;
                        r.week = HoursParser::parse(r.hours);
                    }
                    r.validate();
                    if (excluded(r)) continue;
                    out.push_back(r);
                    ++count;
                } catch (const std::exception& e) {
                    errors.push_back(path + ", dòng " + std::to_string(i + 1) + ": bỏ qua, " + e.what());
                }
            }
        } catch (const std::exception& e) {
            errors.push_back(path + ": " + e.what());
        }
        stats.push_back(std::make_pair(source, count));
    }

    // ---------- Bộ chuyển đổi riêng cho từng nguồn ----------
    static std::string optional(const Json& d, const char* key) {
        const Json* j = d.find(key);
        return j && j->type == Json::String ? j->str : "";
    }
    static int categoryOr(const std::string& text, const char* other) {
        int c = mapCategory(text);
        return c >= 0 ? c : categoryIndex(other);
    }
    static unsigned on(const char* platform) { return 1u << platformIndex(platform); }
    static void setPrice(Restaurant& r, const std::string& text) {
        std::pair<int, int> p = parsePrice(text);
        r.priceMin = p.first;
        r.priceMax = p.second;
    }
    // Xét tên quán, rồi loại món được ghi, rồi loại địa điểm
    static Restaurant fromOsm(const Json& d) {
        Restaurant r;
        r.id = d.at("id").text();
        r.name = d.at("name").text();
        r.lat = d.at("lat").num();
        r.lon = d.at("lon").num();
        r.addr = optional(d, "addr");
        r.hours = optional(d, "opening_hours");
        if (!r.hours.empty()) r.hoursSrc = "OpenStreetMap";
        std::string place = optional(d, "amenity");
        const char* byPlace = place == "cafe" ? "Đồ uống" : place == "fast_food" ? "Fastfood"
                            : place == "ice_cream" || place == "bakery" ? "Ăn vặt/Bánh" : "Khác";
        r.category = mapCategory(r.name);
        if (r.category < 0) r.category = categoryOr(optional(d, "cuisine"), byPlace);
        return r;
    }
    static Restaurant fromGrab(const Json& d) {
        Restaurant r;
        r.id = "G" + d.at("merchantID").text();
        r.name = d.at("name").text();
        r.category = categoryOr(d.at("cuisine").text(), "Khác");
        r.lat = d.at("latlng").at("latitude").num();
        r.lon = d.at("latlng").at("longitude").num();
        r.rating = d.at("rating").num();
        r.platforms = on("GrabFood");
        r.hours = optional(d, "openingHours");
        setPrice(r, optional(d, "priceRange"));
        return r;
    }
    static Restaurant fromShopee(const Json& d) {
        Restaurant r;
        r.id = "S" + d.at("delivery_id").text();
        r.name = d.at("restaurant_name").text();
        r.category = categoryOr(d.at("category_name").text(), "Khác");
        r.lat = d.at("position").at("lat").num();
        r.lon = d.at("position").at("lng").num();
        r.rating = round1(d.at("rating_10").num() / 2);  // thang 10 -> thang 5
        r.platforms = on("ShopeeFood");
        r.hours = optional(d, "hours");
        if (const Json* p = d.find("min_price")) r.priceMin = (int)p->num();
        if (const Json* p = d.find("max_price")) r.priceMax = (int)p->num();
        return r;
    }
    static Restaurant fromGmaps(const Json& d) {
        Restaurant r;
        r.id = "M" + d.at("place_id").text();
        r.name = d.at("title").text();
        r.category = categoryOr(d.at("type").text(), "Khác");
        r.lat = d.at("location").at((size_t)0).num();
        r.lon = d.at("location").at((size_t)1).num();
        r.rating = d.at("stars").num();
        r.platforms = on("Google Maps");
        r.hours = optional(d, "hours");
        setPrice(r, optional(d, "price_text"));
        return r;
    }
};
