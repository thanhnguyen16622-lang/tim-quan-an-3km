// RestaurantService: điều phối các cấu trúc dữ liệu cho mọi chức năng.
#pragma once
#include <algorithm>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <memory>
#include <random>
#include <string>
#include <vector>
#include "../ctdl/hash_table.h"
#include "../ctdl/kd_tree.h"
#include "../ctdl/linked_stack.h"
#include "../ctdl/min_heap.h"
#include "hours.h"
#include "json.h"
#include "loader.h"
#include "recommender.h"

struct HistoryEntry {
    std::string time, kind, detail;
    double lat, lon, radius;
};

struct EditAction {
    enum Kind { Add, Delete, Update } kind;
    RestaurantPtr r;  // quán đã thêm / quán đã xóa / bản cũ trước khi sửa
};

class RestaurantService {
public:
    MultiSourceLoader loader;

    explicit RestaurantService(const std::string& dir) : dir_(dir), rng_(std::random_device{}() ^ (unsigned)std::time(nullptr)) {
        loadHistory();
        if (std::ifstream(dbPath().c_str())) loadDb();
        else reloadSources();
    }

    // Bỏ mọi chỉnh sửa, nạp lại từ các tệp nguồn
    void reloadSources() {
        indexAll(loader.loadAll(dir_));
        undo_.clear();
        std::remove(dbPath().c_str());
    }

    // ---------- Tìm kiếm ----------
    size_t closedCount = 0, guessCount = 0;  // số quán bị ẩn vì đóng cửa, số quán dùng giờ ước tính

    // KD-Tree lấy quán trong bán kính, bảng băm lọc theo món / nền tảng ("" = tất cả), sau đó bỏ
    // các quán đóng cửa tại "when" (nullptr = không xét giờ). knownOnly: bỏ cả quán ước tính giờ.
    std::vector<Found> search(double lat, double lon, double radius, const std::string& category = "",
                              const std::string& platform = "", const When* when = nullptr, bool knownOnly = false) {
        std::vector<Found> found = tree_.queryRadius(lat, lon, radius);
        if (!category.empty()) keepOnly(found, byCategory_->ids(category));
        if (!platform.empty()) keepOnly(found, byPlatform_->ids(platform));
        closedCount = guessCount = 0;
        if (!when) return found;
        std::vector<Found> open;
        for (const Found& f : found) {
            if (!f.r->isOpenAt(*when)) { ++closedCount; continue; }
            if (!f.r->week.known) {
                ++guessCount;
                if (knownOnly) continue;
            }
            open.push_back(f);
        }
        return open;
    }
    Pick suggest(const std::vector<Found>& items) { return rouletteSelect(items, rng_); }
    // Lấy ngẫu nhiên n quán khác nhau, vẫn ưu tiên theo trọng số
    std::vector<Found> sample(std::vector<Found> items, size_t n) {
        std::vector<Found> out;
        while (!items.empty() && out.size() < n) {
            size_t i = rouletteSelect(items, rng_).index;
            out.push_back(items[i]);
            items.erase(items.begin() + i);
        }
        return out;
    }

    RestaurantPtr get(const std::string& id) {
        RestaurantPtr* p = byId_.find(id);
        return p ? *p : nullptr;
    }
    std::vector<RestaurantPtr> findByName(const std::string& text) const {
        std::string key = normalize(text);
        std::vector<RestaurantPtr> out;
        if (key.empty()) return out;
        for (const auto& r : all())
            if (normalize(r->name).find(key) != std::string::npos) out.push_back(r);
        return out;
    }
    std::vector<RestaurantPtr> all() const {
        std::vector<RestaurantPtr> v = byId_.values();
        std::sort(v.begin(), v.end(), [](const RestaurantPtr& a, const RestaurantPtr& b) { return a->id < b->id; });
        return v;
    }
    size_t size() const { return byId_.size(); }
    size_t visited() const { return tree_.visited; }
    size_t treeSize() const { return tree_.size(); }

    // ---------- Thêm / xóa / cập nhật / hoàn tác ----------
    std::string newId() {
        for (int n = 1;; ++n) {
            char buf[16];
            std::snprintf(buf, sizeof buf, "U%04d", n);
            if (!byId_.contains(buf)) return buf;
        }
    }
    void add(const Restaurant& r) {
        if (byId_.contains(r.id)) throw std::invalid_argument("Mã quán đã tồn tại");
        RestaurantPtr p = make(r);
        put(p);
        undo_.push(EditAction{EditAction::Add, p});
        save();
    }
    void remove(const std::string& id) {
        RestaurantPtr r = require(id);
        take(r);
        undo_.push(EditAction{EditAction::Delete, r});
        save();
    }
    void update(const Restaurant& changed) {  // thay thông tin của quán có cùng mã
        RestaurantPtr old = require(changed.id), next = make(changed);
        take(old);
        put(next);
        undo_.push(EditAction{EditAction::Update, old});
        save();
    }
    // Hoàn tác thao tác gần nhất. Trả về mô tả, hoặc "" nếu không còn gì.
    std::string undo() {
        if (undo_.empty()) return "";
        EditAction a = undo_.pop();
        std::string text;
        if (a.kind == EditAction::Add) {
            take(require(a.r->id));
            text = "Đã hoàn tác THÊM: gỡ quán " + a.r->name;
        } else if (a.kind == EditAction::Delete) {
            put(a.r);
            text = "Đã hoàn tác XÓA: khôi phục quán " + a.r->name;
        } else {
            take(require(a.r->id));
            put(a.r);
            text = "Đã hoàn tác CẬP NHẬT: trả lại thông tin cũ của " + a.r->name;
        }
        save();
        return text;
    }
    size_t undoCount() const { return undo_.size(); }

    // ---------- Lịch sử ----------
    void log(const std::string& kind, double lat, double lon, double radius, const std::string& detail) {
        std::time_t now = std::time(nullptr);
        char buf[32];
        std::strftime(buf, sizeof buf, "%d/%m/%Y %H:%M:%S", std::localtime(&now));
        history_.addFirst(HistoryEntry{buf, kind, detail, lat, lon, radius});
        std::vector<HistoryEntry> list = history_.first(200);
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
    std::vector<HistoryEntry> history(size_t limit) const { return history_.first(limit); }

private:
    std::string dir_;
    HashTable<RestaurantPtr> byId_;
    std::unique_ptr<RestaurantIndex> byCategory_, byPlatform_;
    RestaurantKDTree tree_;
    HistoryStack<EditAction> undo_;
    LinkedList<HistoryEntry> history_;
    std::mt19937 rng_;
    HoursEstimator estimator_;

    std::string dbPath() const { return dir_ + "/quan_an.json"; }
    std::string historyPath() const { return dir_ + "/lich_su.json"; }

    static void keepOnly(std::vector<Found>& items, IdSet* ids) {
        std::vector<Found> kept;
        if (ids) for (const auto& f : items) if (ids->contains(f.r->id)) kept.push_back(f);
        items.swap(kept);
    }
    RestaurantPtr require(const std::string& id) {
        RestaurantPtr r = get(id);
        if (!r) throw std::invalid_argument("Không có quán mã " + id);
        return r;
    }

    // Tạo quán từ dữ liệu đã nhập, đọc lịch mở cửa và kèm giờ ước tính nếu chưa rõ giờ
    RestaurantPtr make(Restaurant r) {
        r.validate();
        r.week = HoursParser::parse(r.hours);
        r.guess = r.week.known ? Week() : estimator_.guess(r);
        return std::make_shared<const Restaurant>(r);
    }

    void indexAll(std::vector<Restaurant> list) {
        for (Restaurant& r : list) r.week = HoursParser::parse(r.hours);
        estimator_.learn(list);
        byId_ = HashTable<RestaurantPtr>();
        byCategory_.reset(new RestaurantIndex());
        byPlatform_.reset(new RestaurantIndex());
        std::vector<RestaurantPtr> ptrs;
        for (const auto& r : list) {
            ptrs.push_back(make(r));
            putIndex(ptrs.back());
        }
        tree_.build(ptrs);
    }
    void putIndex(const RestaurantPtr& r) {
        byId_.put(r->id, r);
        byCategory_->add(r->category, r->id);
        for (const auto& p : r->platforms) byPlatform_->add(p, r->id);
    }
    void put(const RestaurantPtr& r) {
        putIndex(r);
        tree_.insert(r);
    }
    void take(const RestaurantPtr& r) {
        byId_.remove(r->id);
        byCategory_->remove(r->category, r->id);
        for (const auto& p : r->platforms) byPlatform_->remove(p, r->id);
        tree_.remove(r);
    }

    void save() const {
        Json j = Json::array();
        for (const auto& r : all()) {
            Json o = Json::object(), ps = Json::array();
            for (const auto& p : r->platforms) ps.items.push_back(p);
            o.set("id", r->id).set("name", r->name).set("category", r->category)
             .set("lat", r->lat).set("lon", r->lon).set("rating", r->hasRating() ? Json(r->rating) : Json())
             .set("hours", r->hours).set("hours_src", r->hoursSrc).set("addr", r->addr)
             .set("price_min", r->priceMin).set("price_max", r->priceMax).set("platforms", ps);
            j.items.push_back(o);
        }
        saveText(dbPath(), j.dump());
    }
    void loadDb() {
        std::vector<Restaurant> list;
        Json j = Json::load(dbPath());
        for (const Json& o : j.items) {
            Restaurant r;
            r.id = o.at("id").text();
            r.name = o.at("name").text();
            r.category = o.at("category").text();
            r.lat = o.at("lat").num();
            r.lon = o.at("lon").num();
            r.rating = o.at("rating").type == Json::Null ? -1 : o.at("rating").num();
            r.hours = o.at("hours").text();
            r.hoursSrc = o.at("hours_src").text();
            r.addr = o.at("addr").text();
            r.priceMin = (int)o.at("price_min").num();
            r.priceMax = (int)o.at("price_max").num();
            for (const Json& p : o.at("platforms").items) r.platforms.push_back(p.text());
            r.validate();
            list.push_back(r);
        }
        indexAll(list);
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
