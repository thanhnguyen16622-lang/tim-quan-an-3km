// LÕI TÌM QUÁN: phối hợp các cấu trúc dữ liệu và thuật toán cho mọi chức năng.
// Chương trình Console và trang web dùng chung lớp này.
//
//   KD-Tree     tìm quán trong bán kính, tìm K quán gần nhất
//   Bảng băm    tìm quán theo mã, lọc theo loại món và nền tảng
//   Cây Trie    gợi ý tên quán theo mấy chữ đầu
//   Cây AVL     danh sách quán theo thứ tự A-Z
//   Heap        chọn K quán đứng đầu
//   Ngăn xếp    hoàn tác thêm, sửa, xóa
//   Đồ thị      lộ trình ăn uống, khu nhiều quán
#pragma once
#include "../ctdl/bang_bam.h"
#include "../ctdl/cay_avl.h"
#include "../ctdl/cay_kd_tree.h"
#include "../ctdl/cay_trie.h"
#include "../ctdl/ngan_xep.h"
#include "../thuat_toan/chon_ngau_nhien.h"
#include "../thuat_toan/tim_kiem.h"
#include "danh_muc.h"
#include "khu_nhieu_quan.h"
#include "lich_mo_cua.h"
#include "lo_trinh.h"

// Những thông tin của quán cần cho việc tính toán
struct Place {
    Text code, name;     // mã quán; tên đã bỏ dấu, viết thường: "pho hoa"
    double lat, lon;
    double rating;       // 0 - 5; -1 = chưa có điểm
    int category;        // số thứ tự loại món
    unsigned platforms;  // bit thứ i bằng 1: quán có trên nền tảng thứ i
    bool guessed;        // lịch mở cửa là giờ ước tính
    Week week;

    Place() : lat(0), lon(0), rating(-1), category(0), platforms(0), guessed(true) {}
};

// Điều kiện lọc quán
struct Filter {
    enum Hours { AnyHours, KnownOnly, GuessedOnly };
    int category, platform;  // -1 = tất cả
    When when;               // day = -1: không xét giờ mở cửa
    Hours hours;             // KnownOnly: bỏ quán chỉ có giờ ước tính; GuessedOnly: chỉ lấy các quán đó

    Filter() : category(-1), platform(-1), when(When{-1, 0}), hours(AnyHours) {}
};

// Khóa của cây AVL: xếp theo tên, trùng tên thì theo số thứ tự
struct NameKey {
    Text name;
    int id;
    friend bool operator<(const NameKey& a, const NameKey& b) {
        if (a.name < b.name) return true;
        return !(b.name < a.name) && a.id < b.id;
    }
};

class FoodEngine {
public:
    // Số liệu của lần gọi search gần nhất
    int closedCount;  // số quán bị ẩn vì đóng cửa
    int guessCount;   // số quán mở cửa theo giờ ước tính

    FoodEngine() : closedCount(0), guessCount(0) {}

    // Nạp toàn bộ danh sách, dựng mọi chỉ mục. O(N log N). Quán thứ i có số thứ tự i.
    void load(const DynamicArray<Place>& places) {
        places_ = places;
        byCode_.clear();
        byCategory_.clear();
        byPlatform_.clear();
        names_.clear();
        words_.clear();
        undo_.clear();
        DynamicArray<GeoPoint> points;
        for (int i = 0; i < (int)places.size(); ++i) {
            addToIndexes(i);
            points.push_back(pointOf(i));
        }
        tree_.build(points);
    }

    // ==================== TÌM KIẾM ====================

    // Quán trong bán kính: KD-Tree lấy theo vị trí, bảng băm lọc loại món và nền tảng,
    // sau đó bỏ các quán đóng cửa.
    DynamicArray<Hit> search(double lat, double lon, double radiusKm, const Filter& f) {
        Matcher match(*this, f);
        DynamicArray<Hit> out;
        closedCount = guessCount = 0;
        for (const Hit& h : tree_.radiusSearch(lat, lon, radiusKm)) {
            if (!match.inGroup(h.id)) continue;
            if (!match.isOpen(h.id)) { ++closedCount; continue; }
            guessCount += places_[(size_t)h.id].guessed;
            if (match.hoursOk(h.id)) out.push_back(h);
        }
        return out;
    }
    // K quán gần nhất thỏa điều kiện, không giới hạn bán kính
    DynamicArray<Hit> nearest(double lat, double lon, size_t k, const Filter& f) const {
        return tree_.nearestSearch(lat, lon, k, Matcher(*this, f));
    }
    // Số thứ tự của quán có mã "code", hoặc -1. Bảng băm, trung bình O(1).
    int findByCode(const Text& code) const {
        const int* id = byCode_.find(code);
        return id ? *id : -1;
    }
    // Gõ tới đâu gợi ý tới đó: mỗi chữ đã gõ là phần đầu của một từ trong tên, "hig cof" -> "highlands coffee".
    // Cây Trie tìm từng chữ, bảng băm đếm xem quán nào khớp đủ các chữ.
    DynamicArray<int> findByPrefix(const Text& typed) const {
        DynamicArray<Text> parts = splitWords(typed);
        DynamicArray<int> out;
        HashTable<int, int> matched;  // quán -> số chữ đã khớp
        for (int i = 0; i < (int)parts.size(); ++i)
            for (int id : words_.prefixSearch(parts[(size_t)i])) {
                int& count = matched.findOrAdd(id);
                if (count != i) continue;  // đã trượt ở chữ trước, hoặc chữ này đã được tính
                if (++count == (int)parts.size()) out.push_back(id);
            }
        return out;
    }
    // Tên chứa chuỗi "part" ở bất kỳ đâu, theo thứ tự A-Z. KMP trên từng tên.
    DynamicArray<int> findByText(const Text& part) const {
        DynamicArray<int> fail = kmpTable(part), out;
        for (int id : page(0, size())) if (kmpSearch(places_[(size_t)id].name, part, fail) >= 0) out.push_back(id);
        return out;
    }

    // ==================== SẮP XẾP ====================

    // K quán đứng đầu theo khoảng cách hoặc theo điểm (cùng điểm thì quán gần hơn đứng trước). Min-Heap.
    DynamicArray<Hit> top(const DynamicArray<Hit>& items, size_t k, bool byRating) const {
        return byRating ? topK(items, k, HigherRating{&places_}) : topK(items, k, NearerHit());
    }
    // "count" quán theo thứ tự A-Z, bắt đầu từ quán thứ "from". Cây AVL, O(log N + count).
    DynamicArray<int> page(int from, int count) const {
        DynamicArray<int> out;
        for (const NameKey& key : names_.slice(from, count)) out.push_back(key.id);
        return out;
    }
    // Khoảng cách tới từng quán trong danh sách
    DynamicArray<Hit> measure(double lat, double lon, const DynamicArray<int>& ids) const {
        DynamicArray<Hit> out;
        for (int id : ids) {
            const Place& p = places_[(size_t)id];
            out.push_back(Hit{haversine(lat, lon, p.lat, p.lon), id});
        }
        return out;
    }

    // ==================== CHỌN NGẪU NHIÊN ====================

    RouletteWheel wheel(const DynamicArray<Hit>& items) const {
        RouletteWheel w;
        for (const Hit& h : items) w.add(rouletteWeight(places_[(size_t)h.id].rating, h.distance));
        return w;
    }
    // Lấy n quán khác nhau, vẫn ưu tiên theo trọng số
    DynamicArray<Hit> sample(DynamicArray<Hit> items, size_t n, Random& random) const {
        DynamicArray<Hit> out;
        while (!items.empty() && out.size() < n) {
            size_t i = wheel(items).pick(random.real());
            out.push_back(items[i]);
            items.removeAt(i);
        }
        return out;
    }

    // ==================== ĐỒ THỊ ====================

    // Lộ trình ngắn nhất ghé lần lượt mỗi loại món trong "stages" một quán, các quán nằm trong bán kính.
    // Các loại món phải khác nhau. filter.category bị bỏ qua.
    Tour tour(double lat, double lon, double radiusKm, const DynamicArray<int>& stages, bool backHome, Filter f) const {
        // Cách tham lam: chặng nào cũng đi tới quán gần nhất. Kết quả là cận trên cho lộ trình tốt nhất.
        double greedy = 0, y = lat, x = lon;
        for (int stage : stages) {
            f.category = stage;
            Within match = {Matcher(*this, f), this, lat, lon, radiusKm};
            DynamicArray<Hit> next = tree_.nearestSearch(y, x, 1, match);
            if (next.empty()) return Tour();
            greedy += next[0].distance;
            y = places_[(size_t)next[0].id].lat;
            x = places_[(size_t)next[0].id].lon;
        }
        if (backHome) greedy += haversine(y, x, lat, lon);
        // Quán xa hơn cận trên (khứ hồi: xa hơn nửa cận trên) không thể nằm trong lộ trình ngắn nhất
        double limit = smaller(radiusKm, (backHome ? greedy / 2 : greedy) + 1e-9);
        DynamicArray<Hit> around = tree_.radiusSearch(lat, lon, limit);
        DynamicArray<DynamicArray<GeoPoint>> layers;
        for (int stage : stages) {
            f.category = stage;
            Matcher match(*this, f);
            layers.push_back(DynamicArray<GeoPoint>());
            for (const Hit& h : around) if (match(h.id)) layers.back().push_back(pointOf(h.id));
        }
        Tour best = shortestTour(lat, lon, layers, backHome);
        best.greedy = greedy;
        return best;
    }
    // Các khu có từ minPlaces quán trở lên, hai quán liền nhau trong khu cách nhau không quá gapKm
    DynamicArray<Area> areas(const DynamicArray<Hit>& items, double gapKm, size_t minPlaces) const {
        DynamicArray<GeoPoint> points;
        for (const Hit& h : items) points.push_back(pointOf(h.id));
        return findAreas(points, gapKm, minPlaces);
    }

    // ==================== THÊM, SỬA, XÓA, HOÀN TÁC ====================

    // Mỗi lần thêm hoặc sửa tạo một bản ghi mới với số thứ tự mới; bản cũ được giữ lại để hoàn tác.
    struct Change {
        int removed, added;  // số thứ tự bản bị gỡ và bản được đưa vào, -1 nếu không có
    };
    int add(const Place& p) {
        int id = append(p);
        undo_.push(Change{-1, id});
        return id;
    }
    void remove(int id) {
        takeOut(id);
        undo_.push(Change{id, -1});
    }
    int update(int id, const Place& p) {
        takeOut(id);
        int next = append(p);
        undo_.push(Change{id, next});
        return next;
    }
    // Hoàn tác thao tác gần nhất. Trả về {-1, -1} nếu không còn gì.
    Change undo() {
        if (undo_.empty()) return Change{-1, -1};
        Change c = undo_.pop();
        if (c.added >= 0) takeOut(c.added);
        if (c.removed >= 0) putIn(c.removed);
        return c;
    }
    int undoCount() const { return (int)undo_.size(); }

    // ==================== THÔNG TIN ====================

    const Place& at(int id) const { return places_[(size_t)id]; }
    int size() const { return tree_.size(); }
    const KDTree& tree() const { return tree_; }
    const AvlTree<NameKey>& names() const { return names_; }
    const Trie<int>& words() const { return words_; }

private:
    DynamicArray<Place> places_;  // gồm cả bản đã xóa hoặc đã bị thay; các chỉ mục chỉ chứa bản đang dùng
    KDTree tree_;
    HashTable<Text, int> byCode_;
    PlaceIndex byCategory_, byPlatform_;
    AvlTree<NameKey> names_;
    Trie<int> words_;
    Stack<Change> undo_;

    // Kiểm tra một quán theo điều kiện lọc. Hai tập quán được lấy một lần từ bảng băm rồi dùng cho mọi quán.
    class Matcher {
    public:
        Matcher(const FoodEngine& e, const Filter& f)
            : places_(e.places_), f_(f),
              category_(f.category < 0 ? nullptr : &e.byCategory_.ids(categoryName(f.category))),
              platform_(f.platform < 0 ? nullptr : &e.byPlatform_.ids(platformName(f.platform))) {}

        bool inGroup(int id) const {
            return (!category_ || category_->contains(id)) && (!platform_ || platform_->contains(id));
        }
        bool isOpen(int id) const { return f_.when.day < 0 || places_[(size_t)id].week.isOpenAt(f_.when); }
        bool hoursOk(int id) const {
            return f_.hours == Filter::AnyHours || places_[(size_t)id].guessed == (f_.hours == Filter::GuessedOnly);
        }
        bool operator()(int id) const { return hoursOk(id) && inGroup(id) && isOpen(id); }

    private:
        const DynamicArray<Place>& places_;
        Filter f_;
        const IdSet *category_, *platform_;
    };
    // Như trên, thêm điều kiện nằm trong bán kính quanh điểm xuất phát (dùng khi tìm lộ trình)
    struct Within {
        Matcher match;
        const FoodEngine* engine;
        double lat, lon, radiusKm;
        bool operator()(int id) const {
            const Place& p = engine->at(id);
            return match(id) && haversine(lat, lon, p.lat, p.lon) <= radiusKm;
        }
    };
    struct HigherRating {
        const DynamicArray<Place>* places;
        bool operator()(const Hit& a, const Hit& b) const {
            double x = (*places)[(size_t)a.id].rating, y = (*places)[(size_t)b.id].rating;
            return x != y ? x > y : NearerHit()(a, b);
        }
    };

    // Tên không có chữ cái Latin (tiếng Nhật, Hàn...) thì xếp cuối danh sách
    NameKey nameKey(int id) const {
        const Text& name = places_[(size_t)id].name;
        return NameKey{name.empty() ? Text("~") : name, id};
    }
    GeoPoint pointOf(int id) const { return GeoPoint{{places_[(size_t)id].lat, places_[(size_t)id].lon}, id}; }

    int append(const Place& p) {
        int id = (int)places_.size();
        places_.push_back(p);
        putIn(id);
        return id;
    }
    void putIn(int id) {
        addToIndexes(id);
        tree_.insert(places_[(size_t)id].lat, places_[(size_t)id].lon, id);
    }
    void takeOut(int id) {
        const Place& p = places_[(size_t)id];
        byCode_.remove(p.code);
        byCategory_.remove(categoryName(p.category), id);
        for (int i = 0; i < PLATFORM_COUNT; ++i) if (p.platforms >> i & 1) byPlatform_.remove(platformName(i), id);
        names_.remove(nameKey(id));
        for (const Text& w : splitWords(p.name)) words_.remove(w, id);
        tree_.remove(p.lat, p.lon, id);
    }
    void addToIndexes(int id) {
        const Place& p = places_[(size_t)id];
        byCode_.put(p.code, id);
        byCategory_.add(categoryName(p.category), id);
        for (int i = 0; i < PLATFORM_COUNT; ++i) if (p.platforms >> i & 1) byPlatform_.add(platformName(i), id);
        names_.insert(nameKey(id));
        for (const Text& w : splitWords(p.name)) words_.add(w, id);
    }
};
