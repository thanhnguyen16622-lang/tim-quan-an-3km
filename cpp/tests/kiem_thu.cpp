// Kiểm thử: g++ -std=gnu++11 -O2 tests/kiem_thu.cpp -o kiem_thu  (chạy ở thư mục gốc)
#ifdef _MSC_VER
#pragma execution_character_set("utf-8")
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <map>
#include <set>
#include "../giao_dien/he_dieu_hanh.h"
#include "../nghiep_vu/dich_vu.h"
#include "../nghiep_vu/do_toc_do.h"

static int passed = 0, failed = 0;
#define CHECK(cond) do { if (cond) ++passed; else { ++failed; \
    std::cout << "SAI: dòng " << __LINE__ << ": " << #cond << "\n"; } } while (0)

struct Less { bool operator()(int a, int b) const { return a < b; } };
struct OddOnly { bool operator()(int id) const { return id % 2 != 0; } };

static std::string str(const Text& t) { return std::string(t.data(), t.size()); }
static std::set<int> idsOf(const DynamicArray<Hit>& hits) {
    std::set<int> s;
    for (const Hit& h : hits) s.insert(h.id);
    return s;
}
static std::string randomWord(Random& random, const char* letters, int maxLength) {
    std::string s, set = letters;
    for (int n = random.below(maxLength + 1); n > 0; --n) s += set[(size_t)random.below((int)set.size())];
    return s;
}

// ==================== CẤU TRÚC DỮ LIỆU ====================
static void testStructures() {
    Random random(2);
    {   // Mảng động, chuỗi
        DynamicArray<int> a;
        for (int i = 0; i < 100; ++i) a.push_back(i);
        a.removeAt(0);
        a.removeAt(98);
        CHECK(a.size() == 98 && a[0] == 1 && a.back() == 98);
        DynamicArray<int> b = a;
        b[0] = 7;
        CHECK(a[0] == 1 && b.size() == 98);
        CHECK(splitWords("  com   tam co ba ").size() == 4 && str(splitWords("com tam")[1]) == "tam");
        CHECK(Text("ab") < Text("abc") && !(Text("b") < Text("abc")) && Text("a") + "b" == Text("ab"));
    }
    {   // Hàng đợi, ngăn xếp, danh sách liên kết
        Queue<int> q;
        int in = 0, out = 0;
        bool fifo = true;
        for (int i = 0; i < 2000; ++i) {
            if (random.below(5) < 3) q.push(in++);
            else if (!q.empty()) fifo = fifo && q.pop() == out++;
        }
        CHECK(fifo && (int)q.size() == in - out);
        Stack<int> s;
        s.push(1);
        s.push(2);
        CHECK(s.pop() == 2 && s.pop() == 1 && s.empty());
        LinkedList<int> l;
        for (int i = 0; i < 5; ++i) l.addFirst(i);
        CHECK(l.first(2).size() == 2 && l.first(2)[0] == 4 && l.first(99).size() == 5);
    }
    {   // Heap và Top-K
        std::vector<int> v;
        MinHeap<int, Less> heap((Less()));
        for (int i = 0; i < 300; ++i) { v.push_back(random.below(50)); heap.push(v.back()); }
        std::sort(v.begin(), v.end());
        bool sorted = true;
        for (int x : v) sorted = sorted && heap.pop() == x;
        CHECK(sorted && heap.empty());
        DynamicArray<int> a;
        for (int x : {5, 1, 4, 2, 3}) a.push_back(x);
        CHECK(topK(a, 2, Less()).size() == 2 && topK(a, 2, Less())[1] == 2 && topK(a, 9, Less()).size() == 5);
    }
    {   // Bảng băm so với std::map, bắt đầu từ 2 ô để có nhiều đụng độ và mở rộng bảng
        HashTable<Text, int> h(2);
        std::map<std::string, int> m;
        bool same = true;
        for (int i = 0; i < 20000; ++i) {
            std::string k = std::to_string(random.below(1500));
            if (random.below(3)) { h.put(toText(k), i); m[k] = i; }
            else same = same && h.remove(toText(k)) == (m.erase(k) > 0);
            const int* p = h.find(toText(k));
            same = same && h.size() == m.size() && (p ? m.count(k) && m[k] == *p : !m.count(k));
        }
        CHECK(same && h.size() * 4 <= h.bucketCount() * 3);
    }
    {   // Cây AVL so với std::set
        AvlTree<int> t;
        std::set<int> s;
        bool same = true;
        for (int i = 0; i < 20000; ++i) {
            int x = random.below(3000);
            if (random.below(2)) same = same && t.insert(x) == s.insert(x).second;
            else same = same && t.remove(x) == (s.erase(x) > 0);
            same = same && t.size() == (int)s.size() && t.search(x) == (s.count(x) > 0);
        }
        DynamicArray<int> all = t.slice(0, 9999), part = t.slice(10, 5);
        CHECK(same && all.size() == s.size() && std::equal(s.begin(), s.end(), all.begin()));
        CHECK(part.size() == 5 && part[0] == all[10] && part[4] == all[14] && t.slice(99999, 5).empty());
        AvlTree<int> up;  // chèn tăng dần: cây nhị phân thường sẽ cao 10000 tầng
        for (int i = 0; i < 10000; ++i) up.insert(i);
        CHECK(up.height() <= 14);
    }
    {   // Cây Trie so với duyệt toàn bộ
        Trie<int> t;
        std::vector<std::pair<std::string, int>> all;
        bool same = true;
        for (int i = 0; i < 3000; ++i) {
            if (all.empty() || random.below(3)) {
                all.push_back(std::make_pair("a" + randomWord(random, "abc19", 4), i));
                t.add(toText(all.back().first), i);
            } else {
                size_t k = (size_t)random.below((int)all.size());
                t.remove(toText(all[k].first), all[k].second);
                all.erase(all.begin() + (long)k);
            }
            std::string prefix = randomWord(random, "abc19", 3);
            std::multiset<int> a, b;
            for (int x : t.prefixSearch(toText(prefix))) a.insert(x);
            for (const auto& e : all) if (e.first.compare(0, prefix.size(), prefix) == 0) b.insert(e.second);
            same = same && a == b;
        }
        CHECK(same);
        for (const auto& e : all) t.remove(toText(e.first), e.second);
        CHECK(t.nodeCount() == 1);
    }
}

// ==================== TÌM KIẾM ====================
struct InCircle {
    double lat, lon, km;
    bool operator()(const GeoPoint& p) const { return haversine(lat, lon, p.at[0], p.at[1]) <= km; }
};
static void testSearch() {
    CHECK(std::fabs(haversine(0, 0, 0, 1) - 111.195) < 0.01 && haversine(10, 106, 10, 106) == 0);

    // KD-Tree: thêm, xóa ngẫu nhiên, cố ý nhiều tọa độ trùng; so với tìm kiếm tuần tự và sắp xếp
    Random random(1);
    DynamicArray<GeoPoint> items;
    auto next = [&](int id) { return GeoPoint{{10.8 + random.below(11) / 100.0, 106.7 + random.below(11) / 100.0}, id}; };
    for (int i = 0; i < 300; ++i) items.push_back(next(i));
    KDTree tree;
    tree.build(items);
    bool radius = true, nearest = true, removed = true;
    for (int i = 300; i < 2300; ++i) {
        if (random.below(2)) {
            items.push_back(next(i));
            tree.insert(items.back().at[0], items.back().at[1], i);
        } else if (!items.empty()) {
            size_t k = (size_t)random.below((int)items.size());
            removed = removed && tree.remove(items[k].at[0], items[k].at[1], items[k].id);
            items.removeAt(k);
        }
        InCircle circle = {random.between(10.8, 10.9), random.between(106.7, 106.8), 3};
        std::set<int> expect;
        for (int k : linearSearch(items, circle)) expect.insert(items[(size_t)k].id);
        radius = radius && idsOf(tree.radiusSearch(circle.lat, circle.lon, 3)) == expect && tree.size() == (int)items.size();

        std::vector<double> distances;
        for (const GeoPoint& p : items) if (p.id % 2) distances.push_back(haversine(circle.lat, circle.lon, p.at[0], p.at[1]));
        std::sort(distances.begin(), distances.end());
        DynamicArray<Hit> closest = tree.nearestSearch(circle.lat, circle.lon, 7, OddOnly());
        nearest = nearest && closest.size() == (std::min)(distances.size(), (size_t)7);
        for (size_t k = 0; k < closest.size(); ++k) nearest = nearest && std::fabs(closest[k].distance - distances[k]) < 1e-12 && closest[k].id % 2;
    }
    CHECK(radius);
    CHECK(nearest);
    CHECK(removed && !tree.remove(10.85, 106.75, 99999));
    for (const GeoPoint& p : items) tree.remove(p.at[0], p.at[1], p.id);
    CHECK(tree.size() == 0 && tree.height() == 0);
    for (int i = 0; i < 2000; ++i) tree.insert(i / 1000.0, i / 1000.0, i);  // chèn tăng dần: cây phải tự dựng lại
    CHECK(tree.height() < 50);

    // Tìm kiếm nhị phân so với std::upper_bound
    DynamicArray<double> a;
    for (int i = 0; i < 100; ++i) a.push_back((a.empty() ? 0 : a.back()) + random.below(3));
    bool same = true;
    for (double x = -1; x < a.back() + 2; x += 0.5) same = same && binarySearch(a, x) == (size_t)(std::upper_bound(a.begin(), a.end(), x) - a.begin());
    CHECK(same);

    // KMP so với std::string::find
    same = true;
    for (int i = 0; i < 50000; ++i) {
        std::string text = randomWord(random, "ab", 30), pattern = randomWord(random, "ab", 6);
        size_t at = text.find(pattern);
        same = same && kmpSearch(toText(text), toText(pattern)) == (at == std::string::npos ? -1 : (int)at);
    }
    CHECK(same);
}

// ==================== SẮP XẾP ====================
static void testSort() {
    Random random(3);
    bool right = true, stable = true, select = true;
    for (int n = 0; n < 300; ++n)
        for (int range : {3, 1000000}) {  // ít giá trị khác nhau, nhiều giá trị khác nhau
            std::vector<int> v((size_t)n), s;
            for (int& x : v) x = random.below(range);
            s = v;
            std::sort(s.begin(), s.end());
            std::vector<int> a = v, b = v, c = v, d = v, e = v;
            insertionSort(a.data(), n, Less());
            mergeSort(b.data(), n, Less());
            quickSort(c.data(), n, Less());
            heapSort(d.data(), n, Less());
            right = right && a == s && b == s && c == s && d == s;
            if (n == 0) continue;
            int k = random.below(n);
            quickSelect(e.data(), n, k, Less());
            select = select && e[(size_t)k] == s[(size_t)k];

            DynamicArray<Hit> hits;
            for (int i = 0; i < n; ++i) hits.push_back(Hit{(double)v[(size_t)i], i});
            mergeSort(hits.data(), n, FartherHit());  // chỉ so khoảng cách, không so số thứ tự
            for (int i = 1; i < n; ++i) stable = stable && (hits[(size_t)i - 1].distance > hits[(size_t)i].distance || hits[(size_t)i - 1].id < hits[(size_t)i].id);
        }
    CHECK(right);
    CHECK(stable);
    CHECK(select);
    for (int kind = 0; kind < 3; ++kind) {  // tăng dần, giảm dần, toàn số bằng nhau: Quick Sort vẫn phải nhanh
        std::vector<int> v(200000);
        for (size_t i = 0; i < v.size(); ++i) v[i] = kind == 0 ? (int)i : kind == 1 ? -(int)i : 7;
        quickSort(v.data(), (int)v.size(), Less());
        CHECK(std::is_sorted(v.begin(), v.end()));
    }
    DynamicArray<int> m;
    for (int x : {9, 1, 5}) m.push_back(x);
    CHECK(median(m) == 5);
    m.push_back(6);
    CHECK(median(m) == 5.5);
}

// ==================== ĐỒ THỊ ====================
static void testGraph() {
    Random random(4);
    bool path = true, reach = true;
    for (int round = 0; round < 200; ++round) {  // so với Floyd - Warshall
        int n = 2 + random.below(12);
        Graph g(n);
        std::vector<std::vector<double>> d((size_t)n, std::vector<double>((size_t)n, 1e18));
        for (size_t i = 0; i < (size_t)n; ++i) d[i][i] = 0;
        for (int e = random.below(n * 3); e > 0; --e) {
            int u = random.below(n), v = random.below(n), w = random.below(20);
            g.addEdge(u, v, w);
            d[(size_t)u][(size_t)v] = (std::min)(d[(size_t)u][(size_t)v], (double)w);
        }
        for (size_t k = 0; k < (size_t)n; ++k)
            for (size_t i = 0; i < (size_t)n; ++i)
                for (size_t j = 0; j < (size_t)n; ++j) d[i][j] = (std::min)(d[i][j], d[i][k] + d[k][j]);
        for (int i = 0; i < n; ++i) {
            DynamicArray<bool> visited((size_t)n, false);
            DynamicArray<int> order = breadthFirstSearch(g, i, visited);
            size_t count = 0;
            for (int j = 0; j < n; ++j) {
                double best = d[(size_t)i][(size_t)j];
                ShortestPath p = dijkstra(g, i, j);
                path = path && (best > 1e17 ? p.length < 0 : p.length == best && p.vertices[0] == i && p.vertices.back() == j);
                reach = reach && visited[(size_t)j] == (best < 1e17);
                count += best < 1e17;
            }
            reach = reach && order.size() == count;
        }
    }
    CHECK(path);
    CHECK(reach);
}

// ==================== XỬ LÝ DỮ LIỆU ====================
static Restaurant make(const std::string& id, double lat, double lon, double rating = 4,
                       const std::string& name = "Quán", const char* platform = "GrabFood") {
    Restaurant r;
    r.id = id;
    r.name = name;
    r.category = categoryIndex("Cơm");
    r.lat = lat;
    r.lon = lon;
    r.rating = rating;
    if (*platform) r.platforms = 1u << platformIndex(platform);
    return r;
}
static bool throws(const Restaurant& r) {
    try { r.validate(); } catch (const std::invalid_argument&) { return true; }
    return false;
}
static double similar(const std::string& a, const std::string& b) { return nameSimilarity(toText(normalize(a)), toText(normalize(b))); }
static bool isCategory(const std::string& name, const char* category) { return mapCategory(name) == categoryIndex(category); }

static void testLogic() {
    CHECK(normalize("  Phở BÒ, Đặc-Biệt! ") == "pho bo dac biet");
    CHECK(editDistance("lotte", "lote") == 1 && editDistance("", "abc") == 3 && editDistance("kitten", "sitting") == 3);
    CHECK(similar("Cơm Tấm Cô Ba", "COM TAM CO BA - Thủ Đức") >= 0.8 && similar("Quán Cơm Tấm Cô Ba", "Cơm Tấm Cô Ba - Thủ Đức") >= 0.8);
    CHECK(similar("Quán Cơm A", "Quán Cơm B") < 0.8 && similar("Cơm Tấm Cô Ba", "Cơm Tấm Cô Tư") < 0.8);
    CHECK(parsePrice("30.000đ - 55.000đ") == std::make_pair(30000, 55000) && parsePrice("") == std::make_pair(0, 0));
    CHECK(isCategory("Phở Hòa", "Bún/Phở") && isCategory("Pho 24", "Bún/Phở") && mapCategory("Góc Phố") == -1);
    CHECK(isCategory("Cơm chay An Lạc", "Món chay") && isCategory("Bún thịt nướng", "Bún/Phở"));
    CHECK(isCategory("HIGHLANDS Coffee", "Đồ uống") && isCategory("QUÁN ỐC 879", "Hải sản") && isCategory("Căn tin A", "Khác"));
    CHECK(isCategory("Bánh Mì Hồng Hoa", "Ăn vặt/Bánh") && isCategory("Com Tam Moc", "Cơm") && isCategory("KFC", "Fastfood"));

    // Khác nền tảng: gộp khi cách < 30 m và tên giống; cùng nguồn: chỉ gộp khi tên trùng hẳn
    auto out = MultiSourceLoader::deduplicate({
        make("1", 10.85, 106.77, 4, "Cơm Tấm Cô Ba", "GrabFood"),
        make("2", 10.8501, 106.77, 5, "Com Tam Co Ba", "ShopeeFood"),     // cách ~11 m: gộp
        make("3", 10.8504, 106.77, 5, "Cơm Tấm Cô Ba", "Google Maps"),    // cách ~44 m: giữ riêng
        make("4", 10.8, 106.7, -1, "Quán A", ""), make("5", 10.80005, 106.7, -1, "Quán A", ""),
        make("6", 10.80005, 106.7, -1, "Quán B", "")});
    CHECK(out.size() == 4 && out[0].platformText() == "GrabFood, ShopeeFood" && out[0].rating == 4.5 && !out[2].hasRating());

    // Vòng xoay: tần suất trúng đúng với trọng số
    Random random(5);
    RouletteWheel wheel;
    const double w[] = {rouletteWeight(5, 0.2), rouletteWeight(2.5, 2.8), rouletteWeight(-1, 1)};
    for (double x : w) wheel.add(x);
    int wins[3] = {0, 0, 0};
    for (int i = 0; i < 60000; ++i) ++wins[wheel.pick(random.real())];
    for (size_t i = 0; i < 3; ++i) {
        CHECK(std::fabs(wheel.chance(i) - w[i] / (w[0] + w[1] + w[2])) < 1e-12);
        CHECK(std::fabs(wins[i] / 60000.0 - wheel.chance(i)) < 0.01);
    }
    CHECK(wheel.pick(0) == 0 && wheel.pick(1) == 2);

    CHECK(throws(make("1", 100, 0)) && throws(make("1", 0, 0, 6)) && throws(make("1", std::nan(""), 0)));
    CHECK(Json::parse(Json(std::string("a\"\\\n<ở>")).dump()).str == "a\"\\\n<ở>");
    CHECK(Json::parse("[\"\\u1edf\", -1.5e2]").items[0].str == "ở");
    bool bad = false;
    try { Json::parse("{\"a\": }"); } catch (const std::exception&) { bad = true; }
    CHECK(bad);
}

static bool openAt(const std::string& hours, int day, int h, int m = 0) {
    Week w = HoursParser::parse(hours);
    return w.known && w.isOpenAt(When{day, h * 60 + m});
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
    CHECK(Week().isOpenAt(When{0, 0}));  // chưa rõ giờ thì vẫn hiển thị
    When t = vietnamTime(1798565820);    // 17:37 ngày 29/12/2026 giờ UTC = 00:37 thứ Tư ở Việt Nam
    CHECK(t.day == 2 && t.minute == 37);
}

// ==================== TOÀN BỘ CHƯƠNG TRÌNH ====================
// Giấu giờ của từng quán đã biết rồi đoán lại, so trạng thái mở/đóng từng giờ trong tuần
static void testEstimator(const std::vector<Restaurant>& all) {
    std::vector<Restaurant> known;
    for (const Restaurant& r : all) if (r.week.known) known.push_back(r);
    int right = 0, total = 0;
    for (size_t i = 0; i < known.size(); ++i) {
        HoursEstimator e;
        for (size_t k = 0; k < known.size(); ++k)
            if (k != i) e.learn(toText(normalize(known[k].name)), known[k].category, known[k].week);
        Week guess = e.guess(toText(normalize(known[i].name)), known[i].category);
        for (int d = 0; d < 7; ++d)
            for (int h = 0; h < 24; ++h, ++total)
                right += known[i].week.isOpenAt(When{d, h * 60 + 15}) == guess.isOpenAt(When{d, h * 60 + 15});
    }
    std::cout << "Giờ ước tính đúng " << 100.0 * right / total << "% trên " << known.size() << " quán đã biết giờ\n";
    CHECK(right > 0.8 * total);
}

// Nội dung của mọi quán đang dùng, để so trước và sau khi hoàn tác
static std::string snapshot(const RestaurantService& s) {
    std::map<std::string, std::string> rows;
    for (int id : s.engine.page(0, s.engine.size())) {
        const Restaurant& r = s.at(id);
        rows[r.id] = r.name + r.categoryText() + Json::numberText(r.rating) + Json::numberText(r.lat) +
                     r.priceText() + r.platformText() + r.hours + r.hoursSrc + r.addr + "\n";
    }
    std::string t;
    for (const auto& row : rows) t += row.first + row.second;
    return t;
}

// Thử mọi cách ghé quán để kiểm tra lộ trình mà Dijkstra tìm được
static double bruteTour(const FoodEngine& e, double y, double x, const std::vector<std::vector<int>>& layers, size_t i, double lat, double lon, bool back) {
    if (i == layers.size()) return back ? haversine(y, x, lat, lon) : 0;
    double best = 1e300;
    for (int id : layers[i]) {
        const Place& p = e.at(id);
        best = (std::min)(best, haversine(y, x, p.lat, p.lon) + bruteTour(e, p.lat, p.lon, layers, i + 1, lat, lon, back));
    }
    return best;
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
        FoodEngine& e = s.engine;
        const double lat = 10.8506, lon = 106.7719;
        const int rice = categoryIndex("Cơm");
        CHECK(s.loader.errors.empty() && s.size() > 4000);
        DynamicArray<int> all = e.page(0, e.size());
        for (int id : all) {
            // Không bịa điểm, giá, nền tảng; quán nào cũng có giờ thật hoặc giờ ước tính
            const Restaurant& r = s.at(id);
            if (r.hasRating() || r.priceMax || r.platforms || r.week.known == r.guess.known || e.findByCode(toText(r.id)) != id) { CHECK(false); break; }
        }
        testEstimator(s.loader.loadAll("data"));

        // Tìm trong bán kính và K quán gần nhất, so với xét từng quán
        std::set<int> food, open;
        std::vector<double> openDistance;
        const When noon = {2, 720}, night = {2, 180};
        for (int id : all) {
            double d = haversine(lat, lon, e.at(id).lat, e.at(id).lon);
            if (e.at(id).week.isOpenAt(noon) && e.at(id).category == rice) openDistance.push_back(d);
            if (d > 3) continue;
            if (e.at(id).category == rice) food.insert(id);
            if (e.at(id).week.isOpenAt(noon)) open.insert(id);
        }
        Filter f;
        f.category = rice;
        CHECK(!food.empty() && idsOf(e.search(lat, lon, 3, f)) == food);
        f.when = noon;
        DynamicArray<Hit> closest = e.nearest(lat, lon, 20, f);
        std::sort(openDistance.begin(), openDistance.end());
        bool same = closest.size() == 20;
        for (size_t i = 0; i < closest.size(); ++i) same = same && std::fabs(closest[i].distance - openDistance[i]) < 1e-12;
        CHECK(same);
        f = Filter();
        f.when = noon;
        DynamicArray<Hit> atNoon = e.search(lat, lon, 3, f);
        int closedNoon = e.closedCount;
        CHECK(idsOf(atNoon) == open);
        f.when = night;
        size_t atNight = e.search(lat, lon, 3, f).size();
        CHECK(atNight < atNoon.size() && atNight + (size_t)e.closedCount == atNoon.size() + (size_t)closedNoon);
        f.when = noon;
        f.hours = Filter::KnownOnly;
        size_t known = e.search(lat, lon, 3, f).size();
        f.hours = Filter::GuessedOnly;
        CHECK(known > 0 && known + e.search(lat, lon, 3, f).size() == atNoon.size());
        CHECK(e.sample(atNoon, 10, s.random).size() == 10 && idsOf(e.sample(atNoon, 10, s.random)).size() == 10);

        // Tìm theo tên
        same = true;
        for (const char* part : {"pho", "hu tieu", "coffee", "com tam", "zzz"}) {
            std::set<int> a, b;
            for (int id : e.findByText(part)) a.insert(id);
            for (int id : all) if (str(e.at(id).name).find(part) != std::string::npos) b.insert(id);
            same = same && a == b;
            for (int id : e.findByPrefix(part))
                for (const Text& w : splitWords(part)) same = same && (" " + str(e.at(id).name)).find(" " + str(w)) != std::string::npos;
        }
        CHECK(same && e.findByPrefix("hig cof").size() > 50 && e.findByPrefix("com tam").size() > 20 && e.findByPrefix("zzz").empty());
        same = true;
        for (size_t i = 1; i < all.size(); ++i) same = same && (e.at(all[i]).name.empty() || !(e.at(all[i]).name < e.at(all[i - 1]).name));
        CHECK(same && all.size() == s.size() && e.page(20, 20)[0] == all[20]);

        // Lộ trình: so với thử mọi cách; không bao giờ dài hơn cách tham lam
        same = true;
        for (int round = 0; round < 12; ++round) {
            DynamicArray<int> stages;
            for (const char* c : {"Cơm", "Đồ uống", "Ăn vặt/Bánh"}) stages.push_back(categoryIndex(c));
            if (round % 3 == 0) stages.pop_back();
            double y = lat + round * 0.0007, x = lon - round * 0.0009;
            bool back = round % 2 == 0;
            f = Filter();
            f.when = noon;
            Tour t = e.tour(y, x, 1.2, stages, back, f);
            std::vector<std::vector<int>> layers;
            for (int c : stages) {
                f.category = c;
                layers.push_back(std::vector<int>());
                for (const Hit& h : e.search(y, x, 1.2, f)) layers.back().push_back(h.id);
            }
            double best = bruteTour(e, y, x, layers, 0, y, x, back);  // rất lớn nếu có chặng không có quán nào
            same = same && (best > 1e200 ? t.stops.empty() : t.stops.size() == stages.size() &&
                            std::fabs(t.length - best) < 1e-9 && t.length <= t.greedy + 1e-9);
        }
        CHECK(same);

        // Khu nhiều quán: mỗi quán thuộc tối đa một khu; quán trong khu có hàng xóm cách không quá 50 m
        f = Filter();
        DynamicArray<Hit> center = e.search(10.7725, 106.698, 3, f);
        DynamicArray<Area> areas = e.areas(center, 0.05, 3);
        std::set<int> seen;
        same = areas.size() > 10;
        for (size_t i = 0; i < areas.size(); ++i) {
            same = same && areas[i].places.size() >= 3 && (i == 0 || areas[i].places.size() <= areas[i - 1].places.size());
            for (int id : areas[i].places) {
                bool neighbor = false;
                for (int other : areas[i].places)
                    neighbor = neighbor || (other != id && haversine(e.at(id).lat, e.at(id).lon, e.at(other).lat, e.at(other).lon) <= 0.05);
                same = same && seen.insert(id).second && neighbor;
            }
        }
        CHECK(same);

        // Thêm, sửa, xóa, hoàn tác
        std::string before = snapshot(s);
        int first = all[0], fifth = all[5];
        Restaurant c = s.at(first);
        c.rating = 1;
        c.priceMin = 1000;
        c.priceMax = 2000;
        c.hours = "08:00-20:00";
        c.platforms = 1u << platformIndex("beFood");
        s.update(first, c);
        int now = e.findByCode(toText(c.id));
        CHECK(now != first && s.at(now).week.known && !s.at(now).guess.known);
        f = Filter();
        f.platform = platformIndex("beFood");
        CHECK(e.search(c.lat, c.lon, 1, f).size() == 1);
        s.add(make(s.newId(), 10.85, 106.77, 4, "Quán mới thêm"));
        CHECK(e.findByPrefix("moi them").size() == 1);
        s.remove(fifth);
        CHECK(snapshot(s) != before && e.findByCode(e.at(fifth).code) < 0 && e.names().size() == e.size());
        CHECK(snapshot(RestaurantService(dir)) == snapshot(s));  // đã lưu xuống tệp
        CHECK(!s.undo().empty() && !s.undo().empty() && !s.undo().empty() && s.undo().empty());
        CHECK(snapshot(s) == before && e.findByPrefix("moi them").empty());

        s.log("A", 1, 2, 3, "cũ");
        s.log("B", 1, 2, 3, "mới");
        DynamicArray<HistoryEntry> h = RestaurantService(dir).history(10);
        CHECK(h.size() == 2 && h[0].detail == "mới");
    }
    for (const char* f : files) std::remove((dir + f).c_str());
    std::remove("output/quan_an.json");
    std::remove("output/lich_su.json");
}

static void testSpeedTests() {  // phần đo tốc độ phải so đúng hai cách tìm và xếp đúng
    SearchTest search(1000, 50, 1);
    search.buildTree();
    search.runLinear();
    double expect = search.found;
    search.runTree();
    CHECK(search.found == expect && expect > 0 && search.visited < 200);
    bool sorted = true;
    for (int order = 0; order < SortTest::ORDERS; ++order)
        for (int a = 0; a < SortTest::ALGORITHMS; ++a) {
            SortTest test(500, (SortTest::Order)order, 1);
            test.reset();
            CHECK(!test.sorted());
            test.run((SortTest::Algorithm)a);
            sorted = sorted && test.sorted();
        }
    CHECK(sorted);
}

int main() {
    setupConsole();
    if (!enterProjectDir()) { std::cout << "Không tìm thấy thư mục data.\n"; return 1; }
    testStructures();
    testSearch();
    testSort();
    testGraph();
    testLogic();
    testHours();
    testService();
    testSpeedTests();
    std::cout << "Đạt " << passed << ", sai " << failed << "\n";
    return failed ? 1 : 0;
}
