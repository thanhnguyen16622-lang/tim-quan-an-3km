// RestaurantService: giữ thông tin đầy đủ của từng quán, lưu tệp, ghi lịch sử;
// mọi việc tìm kiếm, sắp xếp, hoàn tác giao cho lõi tìm quán (FoodEngine).
#pragma once
#include <cstdio>
#include <ctime>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
#include "../ctdl/danh_sach_lien_ket.h"
#include "doc_ghi_json.h"
#include "loi_tim_quan.h"
#include "nap_du_lieu.h"
#include "uoc_tinh_gio.h"

struct HistoryEntry {
    std::string time, kind, detail;
    double lat, lon, radius;
};

class RestaurantService {
public:
    MultiSourceLoader loader;
    FoodEngine engine;
    Random random;

    explicit RestaurantService(const std::string& dir)
        : random((unsigned long long)std::time(nullptr)), dir_(dir) {
        loadHistory();
        if (std::ifstream(dbPath().c_str())) indexAll(loadDb());
        else reloadSources();
    }

    // Bỏ mọi chỉnh sửa, nạp lại từ các tệp nguồn
    void reloadSources() {
        indexAll(loader.loadAll(dir_));
        std::remove(dbPath().c_str());
    }

    // Thông tin quán theo số thứ tự mà lõi tìm quán trả về
    const Restaurant& at(int id) const { return items_[(size_t)id]; }
    size_t size() const { return (size_t)engine.size(); }

    // Tìm theo tên: thử cây Trie với các chữ đầu trước, không có thì dùng KMP tìm ở mọi vị trí
    DynamicArray<int> findByName(const std::string& text) const {
        Text key = toText(normalize(text));
        if (key.empty()) return DynamicArray<int>();
        DynamicArray<int> found = engine.findByPrefix(key);
        return found.empty() ? engine.findByText(key) : found;
    }

    // ---------- Thêm / xóa / cập nhật / hoàn tác ----------
    std::string newId() const {
        for (int n = 1;; ++n) {
            char buf[16];
            std::snprintf(buf, sizeof buf, "U%04d", n);
            if (engine.findByCode(buf) < 0) return buf;
        }
    }
    void add(const Restaurant& r) {
        if (engine.findByCode(toText(r.id)) >= 0) throw std::invalid_argument("Mã quán đã tồn tại");
        items_.push_back(complete(r));
        engine.add(items_.back().toPlace());
        save();
    }
    void remove(int id) {
        engine.remove(id);
        save();
    }
    void update(int id, const Restaurant& changed) {
        items_.push_back(complete(changed));
        engine.update(id, items_.back().toPlace());
        save();
    }
    // Hoàn tác thao tác gần nhất. Trả về mô tả, hoặc "" nếu không còn gì.
    std::string undo() {
        FoodEngine::Change c = engine.undo();
        if (c.added < 0 && c.removed < 0) return "";
        save();
        if (c.removed < 0) return "Đã hoàn tác THÊM: gỡ quán " + at(c.added).name;
        if (c.added < 0) return "Đã hoàn tác XÓA: khôi phục quán " + at(c.removed).name;
        return "Đã hoàn tác CẬP NHẬT: trả lại thông tin cũ của " + at(c.removed).name;
    }

    // ---------- Lịch sử ----------
    void log(const std::string& kind, double lat, double lon, double radius, const std::string& detail) {
        std::time_t now = std::time(nullptr);
        char buf[32];
        std::strftime(buf, sizeof buf, "%d/%m/%Y %H:%M:%S", std::localtime(&now));
        history_.addFirst(HistoryEntry{buf, kind, detail, lat, lon, radius});
        DynamicArray<HistoryEntry> list = history_.first(200);
        Json j = Json::array();
        for (size_t i = list.size(); i-- > 0;) {  // tệp lưu từ cũ đến mới
            const HistoryEntry& h = list[i];
            Json o = Json::object();
            o.set("time", h.time).set("kind", h.kind).set("lat", h.lat).set("lon", h.lon)
             .set("radius", h.radius).set("detail", h.detail);
            j.items.push_back(o);
        }
        saveText(historyPath(), j.dump());
    }
    DynamicArray<HistoryEntry> history(size_t limit) const { return history_.first(limit); }

private:
    std::string dir_;
    DynamicArray<Restaurant> items_;  // cùng số thứ tự với lõi tìm quán
    LinkedList<HistoryEntry> history_;
    HoursEstimator estimator_;

    std::string dbPath() const { return dir_ + "/quan_an.json"; }
    std::string historyPath() const { return dir_ + "/lich_su.json"; }

    // Kiểm tra dữ liệu, đọc lịch mở cửa và kèm giờ ước tính nếu chưa rõ giờ
    Restaurant complete(Restaurant r) const {
        r.validate();
        r.week = HoursParser::parse(r.hours);
        r.guess = r.week.known ? Week() : estimator_.guess(toText(normalize(r.name)), r.category);
        return r;
    }

    void indexAll(const std::vector<Restaurant>& list) {
        estimator_.clear();
        for (const Restaurant& r : list) estimator_.learn(toText(normalize(r.name)), r.category, HoursParser::parse(r.hours));
        items_.clear();
        DynamicArray<Place> places;
        for (const Restaurant& r : list) {
            items_.push_back(complete(r));
            places.push_back(items_.back().toPlace());
        }
        engine.load(places);
    }

    struct SmallerId {
        const DynamicArray<Restaurant>* items;
        bool operator()(int a, int b) const { return (*items)[(size_t)a].id < (*items)[(size_t)b].id; }
    };
    void save() const {
        DynamicArray<int> ids = engine.page(0, engine.size());
        quickSort(ids.data(), (int)ids.size(), SmallerId{&items_});  // tệp lưu theo thứ tự mã quán
        Json j = Json::array();
        for (int id : ids) {
            const Restaurant& r = at(id);
            Json o = Json::object(), ps = Json::array();
            for (int i = 0; i < PLATFORM_COUNT; ++i) if (r.platforms >> i & 1) ps.items.push_back(platformName(i));
            o.set("id", r.id).set("name", r.name).set("category", r.categoryText())
             .set("lat", r.lat).set("lon", r.lon).set("rating", r.hasRating() ? Json(r.rating) : Json())
             .set("hours", r.hours).set("hours_src", r.hoursSrc).set("addr", r.addr)
             .set("price_min", r.priceMin).set("price_max", r.priceMax).set("platforms", ps);
            j.items.push_back(o);
        }
        saveText(dbPath(), j.dump());
    }
    std::vector<Restaurant> loadDb() const {
        std::vector<Restaurant> list;
        Json j = Json::load(dbPath());
        for (const Json& o : j.items) {
            Restaurant r;
            r.id = o.at("id").text();
            r.name = o.at("name").text();
            r.category = categoryIndex(toText(o.at("category").text()));
            if (r.category < 0) r.category = categoryIndex("Khác");
            r.lat = o.at("lat").num();
            r.lon = o.at("lon").num();
            r.rating = o.at("rating").type == Json::Null ? -1 : o.at("rating").num();
            r.hours = o.at("hours").text();
            r.hoursSrc = o.at("hours_src").text();
            r.addr = o.at("addr").text();
            r.priceMin = (int)o.at("price_min").num();
            r.priceMax = (int)o.at("price_max").num();
            for (const Json& p : o.at("platforms").items) {
                int i = platformIndex(toText(p.text()));
                if (i >= 0) r.platforms |= 1u << i;
            }
            list.push_back(r);
        }
        return list;
    }
    void loadHistory() {
        try {
            Json j = Json::load(historyPath());
            for (const Json& o : j.items)
                history_.addFirst(HistoryEntry{o.at("time").text(), o.at("kind").text(), o.at("detail").text(),
                                               o.at("lat").num(), o.at("lon").num(), o.at("radius").num()});
        } catch (const std::exception&) {
            // Chưa có lịch sử ở lần chạy đầu tiên
        }
    }
};
