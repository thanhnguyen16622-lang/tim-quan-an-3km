// Kiểm thử: g++ -std=gnu++11 -O2 tests/test_all.cpp -o kiem_thu  (chạy ở thư mục gốc)
#ifdef _MSC_VER
#pragma execution_character_set("utf-8")
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <cstdio>
#include <iostream>
#include "../giao_dien/platform.h"
#include "../nghiep_vu/benchmark.h"
#include "../nghiep_vu/service.h"

static int passed = 0, failed = 0;
#define CHECK(cond) do { if (cond) ++passed; else { ++failed; \
    std::cout << "SAI: dòng " << __LINE__ << ": " << #cond << "\n"; } } while (0)

static Restaurant make(int i, double lat, double lon, double rating = 4,
                       const std::string& name = "Quán", const std::string& platform = "GrabFood") {
    Restaurant r;
    r.id = "T" + std::to_string(i);
    r.name = name; r.category = "Cơm"; r.lat = lat; r.lon = lon; r.rating = rating;
    if (!platform.empty()) r.platforms.push_back(platform);
    return r;
}
static RestaurantPtr ptr(const Restaurant& r) { return std::make_shared<const Restaurant>(r); }
static bool throws(const Restaurant& r) {
    try { r.validate(); } catch (const std::invalid_argument&) { return true; }
    return false;
}

static void testKdTree() {
    // Thêm/xóa ngẫu nhiên, cố ý nhiều tọa độ trùng; so với duyệt tuần tự
    std::mt19937 rng(1);
    auto rnd = [&](int n) { return (int)(rng() % n); };
    auto next = [&](int i) { return ptr(make(i, 10.8 + rnd(11) / 100.0, 106.7 + rnd(11) / 100.0)); };
    std::vector<RestaurantPtr> items;
    for (int i = 0; i < 300; ++i) items.push_back(next(i));
    RestaurantKDTree tree;
    tree.build(items);
    bool same = true, removed = true;
    for (int i = 300; i < 2300; ++i) {
        if (rnd(2)) { items.push_back(next(i)); tree.insert(items.back()); }
        else if (!items.empty()) {
            size_t k = rnd((int)items.size());
            removed = removed && tree.remove(items[k]);
            items.erase(items.begin() + k);
        }
        double lat = 10.8 + rnd(1000) / 10000.0, lon = 106.7 + rnd(1000) / 10000.0;
        same = same && idSetOf(tree.queryRadius(lat, lon, 3)) == idSetOf(linearSearch(items, lat, lon, 3))
                    && tree.size() == items.size();
    }
    CHECK(same);
    CHECK(removed);
    CHECK(!tree.remove(ptr(make(99999, 10.85, 106.75))));
    for (const auto& r : items) tree.remove(r);
    CHECK(tree.size() == 0 && tree.height() == 0);
    // Chèn theo thứ tự tăng dần: cây phải tự cân bằng lại
    for (int i = 0; i < 2000; ++i) tree.insert(ptr(make(i, i / 1000.0, i / 1000.0)));
    CHECK(tree.height() < 50);
}

static void testStructures() {
    CHECK(std::fabs(haversine(0, 0, 0, 1) - 111.195) < 0.01);
    CHECK(haversine(10, 106, 10, 106) == 0);

    std::mt19937 rng(2);
    std::vector<int> v;
    MinHeap<int, std::less<int>> heap((std::less<int>()));
    for (int i = 0; i < 300; ++i) { v.push_back((int)(rng() % 50)); heap.push(v.back()); }
    std::sort(v.begin(), v.end());
    bool sorted = true;
    for (int x : v) sorted = sorted && heap.pop() == x;
    CHECK(sorted && heap.empty());

    std::vector<Found> f = {{2.0, ptr(make(1, 0, 0, 5))}, {1.0, ptr(make(2, 0, 0, 3))}, {0.5, ptr(make(3, 0, 0, 4))}};
    CHECK(topK(f, 2, false)[0].r->id == "T3" && topK(f, 2, false).size() == 2);
    CHECK(topK(f, 9, true)[0].r->id == "T1" && topK(f, 9, true).size() == 3);

    HashTable<int> h(2);
    for (int i = 0; i < 500; ++i) h.put(std::to_string(i), i);
    h.put("7", -1);
    CHECK(h.size() == 500 && *h.find("7") == -1 && *h.find("499") == 499);
    CHECK(h.remove("7") && !h.remove("7") && !h.contains("7"));

    HistoryStack<int> s;
    s.push(1); s.push(2);
    CHECK(s.pop() == 2 && s.pop() == 1 && s.empty());
}

static void testLogic() {
    CHECK(normalize("  Phở BÒ, Đặc-Biệt! ") == "pho bo dac biet");
    CHECK(nameSimilarity("Cơm Tấm Cô Ba", "COM TAM CO BA - Thủ Đức") >= 0.8);
    CHECK(nameSimilarity("Quán Cơm Tấm Cô Ba", "Cơm Tấm Cô Ba - Thủ Đức") >= 0.8);
    CHECK(nameSimilarity("Quán Cơm A", "Quán Cơm B") < 0.8);
    CHECK(nameSimilarity("Cơm Tấm Cô Ba", "Cơm Tấm Cô Tư") < 0.8);
    CHECK(parsePrice("30.000đ - 55.000đ") == std::make_pair(30000, 55000));
    CHECK(parsePrice("") == std::make_pair(0, 0));
    CHECK(mapCategory("Phở Hòa") == "Bún/Phở" && mapCategory("Pho 24") == "Bún/Phở" && mapCategory("Góc Phố") == "");
    CHECK(mapCategory("Cơm chay An Lạc") == "Món chay" && mapCategory("Bún thịt nướng") == "Bún/Phở");
    CHECK(mapCategory("HIGHLANDS Coffee") == "Đồ uống" && mapCategory("QUÁN ỐC 879") == "Hải sản" && mapCategory("Căn tin A") == "Khác");
    CHECK(mapCategory("Bánh Mì Hồng Hoa") == "Ăn vặt/Bánh" && mapCategory("Com Tam Moc") == "Cơm" && mapCategory("KFC") == "Fastfood");

    // Khác nền tảng: gộp khi cách < 30 m và tên giống; cùng nguồn: chỉ gộp khi tên trùng hẳn
    auto out = MultiSourceLoader::deduplicate({
        make(1, 10.85, 106.77, 4, "Cơm Tấm Cô Ba", "GrabFood"),
        make(2, 10.8501, 106.77, 5, "Com Tam Co Ba", "ShopeeFood"),     // cách ~11 m: gộp
        make(3, 10.8504, 106.77, 5, "Cơm Tấm Cô Ba", "Google Maps"),    // cách ~44 m: giữ riêng
        make(4, 10.8, 106.7, -1, "Quán A", ""), make(5, 10.80005, 106.7, -1, "Quán A", ""),
        make(6, 10.80005, 106.7, -1, "Quán B", "")});
    CHECK(out.size() == 4 && out[0].platforms.size() == 2 && out[0].rating == 4.5);

    std::mt19937 rng(3);
    std::vector<Found> two = {{0.2, ptr(make(1, 0, 0, 5))}, {2.8, ptr(make(2, 0, 0, 2.5))}};
    int wins = 0;
    for (int i = 0; i < 20000; ++i) wins += rouletteSelect(two, rng).index == 0;
    double w1 = 25 / 1.2, w2 = 6.25 / 3.8;
    CHECK(std::fabs(wins / 20000.0 - w1 / (w1 + w2)) < 0.01);

    CHECK(throws(make(1, 100, 0)) && throws(make(1, 0, 0, 6)) && throws(make(1, std::nan(""), 0)));
    CHECK(Json::parse(Json(std::string("a\"\\\n<ở>")).dump()).str == "a\"\\\n<ở>");
    CHECK(Json::parse("[\"\\u1edf\", -1.5e2]").items[0].str == "ở");
    bool bad = false;
    try { Json::parse("{\"a\": }"); } catch (const std::exception&) { bad = true; }
    CHECK(bad);
}

static bool openAt(const std::string& hours, int day, int h, int m = 0) {
    Restaurant r;
    r.week = HoursParser::parse(hours);
    return r.week.known && r.isOpenAt(When{day, h * 60 + m});
}

static void testHours() {  // thứ Hai = 0 ... Chủ nhật = 6
    const char* simple = "7:00 – 21:30";
    CHECK(!openAt(simple, 0, 6, 59) && openAt(simple, 0, 7) && openAt(simple, 6, 21, 29) && !openAt(simple, 6, 21, 30));
    const char* split = "Mo-Fr 11:00-14:00,17:00-22:00; Sa,Su 10:00-22:00";
    CHECK(!openAt(split, 0, 15) && openAt(split, 0, 18) && openAt(split, 5, 15));
    const char* night = "Fr,Sa 17:00-02:00";  // mở tối thứ Sáu, thứ Bảy tới 2 giờ sáng hôm sau
    CHECK(!openAt(night, 4, 1) && openAt(night, 4, 18) && openAt(night, 5, 1) && openAt(night, 6, 1) && !openAt(night, 6, 3) && !openAt(night, 0, 1));
    CHECK(!openAt("We-Mo 07:30-22:30; Tu off", 1, 12) && openAt("We-Mo 07:30-22:30; Tu off", 0, 12));
    CHECK(!openAt("Mo-Sa 10:30-14:00, Mo-Su 16:00-21:00", 6, 12) && openAt("Mo-Sa 10:30-14:00, Mo-Su 16:00-21:00", 5, 12));
    CHECK(openAt("6h30-22h", 0, 7) && openAt("Mo-Su,PH 07:00-21:00", 0, 8) && openAt("24/7", 3, 3) && openAt("Mon-Sun 8:00-22:00", 6, 21));
    CHECK(openAt("07:00-24:00", 2, 23, 59));
    for (const char* bad : {"", "7:00", "Mo-Sa", "7am - late", "Mo-Su 16:00+", "abc", "Mo-", "07:00-", "Mo 7:0-8:00"})
        CHECK(!HoursParser::parse(bad).known);
    CHECK(Restaurant().isOpenAt(When{0, 0}));  // chưa rõ giờ thì vẫn hiển thị
    When t = vietnamTime(1798565820);          // 17:37 ngày 29/12/2026 giờ UTC = 00:37 thứ Tư ở Việt Nam
    CHECK(t.day == 2 && t.minute == 37);
}

// Giấu giờ của từng quán đã biết rồi đoán lại, so trạng thái mở/đóng từng giờ trong tuần
static void testEstimator(const std::vector<Restaurant>& all) {
    std::vector<Restaurant> known;
    for (const auto& r : all) if (r.week.known) known.push_back(r);
    int right = 0, total = 0;
    for (size_t i = 0; i < known.size(); ++i) {
        std::vector<Restaurant> rest = known;
        rest.erase(rest.begin() + i);
        HoursEstimator e;
        e.learn(rest);
        Restaurant g;
        g.week = e.guess(known[i]);
        for (int d = 0; d < 7; ++d)
            for (int h = 0; h < 24; ++h, ++total)
                right += known[i].isOpenAt(When{d, h * 60 + 15}) == g.isOpenAt(When{d, h * 60 + 15});
    }
    std::cout << "Giờ ước tính đúng " << 100.0 * right / total << "% trên " << known.size() << " quán đã biết giờ\n";
    CHECK(right > 0.8 * total);
}

static std::string snapshot(const RestaurantService& s) {
    std::string t;
    for (const auto& r : s.all())
        t += r->id + r->name + r->category + Json::numberText(r->rating) + Json::numberText(r->lat) +
             r->priceText() + r->platformText() + r->hours + r->hoursSrc + r->addr + "\n";
    return t;
}

static void testService() {
    // Dùng thư mục output làm nơi tạm để không đụng tới dữ liệu của chương trình
    const std::string dir = "output";
    const char* files[] = {"/quan_osm.json", "/gio_bo_sung.json"};
    for (const char* f : files) saveText(dir + f, Json::load(std::string("data") + f).dump());
    std::remove("output/quan_an.json");
    std::remove("output/lich_su.json");
    {
        RestaurantService s(dir);
        CHECK(s.loader.errors.empty() && s.size() > 4000 && s.treeSize() == s.size());
        for (const auto& r : s.all()) {
            // Không bịa điểm, giá, nền tảng; quán nào cũng có giờ thật hoặc giờ ước tính
            if (r->hasRating() || r->priceMax || !r->platforms.empty() || r->week.known == r->guess.known) { CHECK(false); break; }
        }
        testEstimator(s.loader.loadAll("data"));

        std::vector<Found> expect, food;
        When noon = {2, 720}, night = {2, 180};
        for (const auto& f : linearSearch(s.all(), 10.8506, 106.7719, 3)) {
            if (f.r->category == "Cơm") food.push_back(f);
            if (f.r->isOpenAt(noon)) expect.push_back(f);
        }
        CHECK(!food.empty() && idSetOf(s.search(10.8506, 106.7719, 3, "Cơm")) == idSetOf(food));
        CHECK(idSetOf(s.search(10.8506, 106.7719, 3, "", "", &noon)) == idSetOf(expect));
        size_t atNoon = s.search(10.8506, 106.7719, 3, "", "", &noon).size(), closedNoon = s.closedCount;
        size_t atNight = s.search(10.8506, 106.7719, 3, "", "", &night).size();
        CHECK(atNight < atNoon && atNight + s.closedCount == atNoon + closedNoon);
        for (const auto& f : s.search(10.8506, 106.7719, 3, "", "", &noon, true)) if (!f.r->week.known) CHECK(false);
        CHECK(s.sample(expect, 10).size() == 10 && idSetOf(s.sample(expect, 10)).size() == 10);

        std::string before = snapshot(s);
        Restaurant e = *s.all()[0];
        e.rating = 1; e.priceMin = 1000; e.priceMax = 2000; e.hours = "08:00-20:00"; e.platforms.push_back("beFood");
        s.update(e);
        CHECK(s.get(e.id)->week.known && !s.get(e.id)->guess.known);
        CHECK(s.search(e.lat, e.lon, 1, "", "beFood").size() == 1);
        Restaurant r = make(0, 10.85, 106.77);
        r.id = s.newId();
        s.add(r);
        s.remove(s.all()[5]->id);
        CHECK(snapshot(s) != before);
        CHECK(snapshot(RestaurantService(dir)) == snapshot(s));  // đã lưu xuống tệp
        CHECK(!s.undo().empty() && !s.undo().empty() && !s.undo().empty() && s.undo().empty());
        CHECK(snapshot(s) == before && s.treeSize() == s.size());

        s.log("A", 1, 2, 3, "cũ");
        s.log("B", 1, 2, 3, "mới");
        auto h = RestaurantService(dir).history(10);
        CHECK(h.size() == 2 && h[0].detail == "mới");
    }
    for (const char* f : files) std::remove((dir + f).c_str());
    std::remove("output/quan_an.json");
    std::remove("output/lich_su.json");
}

int main() {
    setupConsole();
    if (!enterProjectDir()) { std::cout << "Không tìm thấy thư mục data.\n"; return 1; }
    testKdTree();
    testStructures();
    testLogic();
    testHours();
    testService();
    std::cout << "Đạt " << passed << ", sai " << failed << "\n";
    return failed ? 1 : 0;
}
