// CẦU NỐI C++ VỚI TRANG WEB
// Biên dịch tệp này thành WebAssembly (xem bien_dich_web.js), trang web gọi thẳng các hàm bên dưới.
// Toàn bộ tìm kiếm, sắp xếp, đồ thị trên web chạy bằng cùng mã C++ với chương trình Console.
//
// Cách trao đổi dữ liệu: trang web ghi chuỗi vào textBuffer(); kết quả là dãy số thực đọc từ output().
#include "bo_nho_web.h"
#include "../nghiep_vu/do_toc_do.h"
#include "../nghiep_vu/khu_trung.h"
#include "../nghiep_vu/loi_tim_quan.h"
#include "../nghiep_vu/uoc_tinh_gio.h"

struct WebApp {
    FoodEngine engine;
    HoursEstimator hours;
    DuplicateFinder* duplicates;
    DynamicArray<Place> loading;  // các quán đang chờ nạp
    Place draft;                  // quán đang được trang web điền thông tin
    Filter filter;
    DynamicArray<Hit> hits;       // kết quả tìm trong bán kính gần nhất
    RouletteWheel wheel;
    SearchTest* searchTest;
    SortTest* sortTest;
    DynamicArray<char> text;
    DynamicArray<double> out;

    WebApp() : duplicates(new DuplicateFinder()), searchTest(nullptr), sortTest(nullptr) {}
};
static WebApp* app = nullptr;

static Text textAt(int from, int size) { return Text(app->text.data() + from, (size_t)size); }
static void put(double x) { app->out.push_back(x); }
// Ghi danh sách quán ra output(): số thứ tự, khoảng cách, số thứ tự, khoảng cách...
static int putHits(const DynamicArray<Hit>& hits) {
    app->out.clear();
    for (const Hit& h : hits) { put(h.id); put(h.distance); }
    return (int)hits.size();
}
static int putIds(const DynamicArray<int>& ids) {
    app->out.clear();
    for (int id : ids) put(id);
    return (int)ids.size();
}

#pragma GCC visibility push(default)  // các hàm từ đây trở xuống trang web gọi được
extern "C" {

void start() { app = new WebApp(); }
char* textBuffer(int size) {
    if ((int)app->text.size() < size) app->text = DynamicArray<char>((size_t)size, 0);
    return app->text.data();
}
double* output() { return app->out.data(); }

// ==================== NẠP DỮ LIỆU ====================

void clearLoading() {
    delete app->duplicates;
    app->duplicates = new DuplicateFinder();
    app->hours.clear();
    app->loading.clear();
}
// Khử trùng lặp: số thứ tự quán mà bản ghi này thuộc về
int groupOf(double lat, double lon, int platforms, int nameSize) {
    return app->duplicates->put(lat, lon, (unsigned)platforms, textAt(0, nameSize));
}
// textBuffer chứa mã quán rồi tới tên đã bỏ dấu
void draftPlace(double lat, double lon, double rating, int category, int platforms, int guessed, int codeSize, int nameSize) {
    Place& p = app->draft;
    p = Place();
    p.code = textAt(0, codeSize);
    p.name = textAt(codeSize, nameSize);
    p.lat = lat;
    p.lon = lon;
    p.rating = rating;
    p.category = category;
    p.platforms = (unsigned)platforms;
    p.guessed = guessed != 0;
    p.week.known = !p.guessed;
}
void draftShift(int day, int open, int close) {
    app->draft.week.known = true;  // quán chưa rõ giờ: từ đây dùng lịch ước tính
    app->draft.week.days[day].push_back(TimeRange{open, close});
}
void learnHours() { app->hours.learn(app->draft.name, app->draft.category, app->draft.week); }
// Giờ ước tính của quán đang điền: output() = giờ mở, giờ đóng. Trả về 0 nếu không ước tính được.
int guessHours() {
    Week w = app->hours.guess(app->draft.name, app->draft.category);
    app->out.clear();
    if (!w.known) return 0;
    put(w.days[0][0].open);
    put(w.days[0][0].close);
    return 1;
}
void queueDraft() { app->loading.push_back(app->draft); }
void buildEngine() {
    app->engine.load(app->loading);
    app->loading.clear();
}

// ==================== THÊM, SỬA, XÓA, HOÀN TÁC ====================

int addDraft() { return app->engine.add(app->draft); }
int updateDraft(int id) { return app->engine.update(id, app->draft); }
void removePlace(int id) { app->engine.remove(id); }
// output() = số thứ tự bản được khôi phục, bản bị gỡ (-1 nếu không có). Trả về 0 nếu không còn gì để hoàn tác.
int undoChange() {
    FoodEngine::Change c = app->engine.undo();
    app->out.clear();
    put(c.removed);
    put(c.added);
    return c.removed >= 0 || c.added >= 0;
}

// ==================== TÌM KIẾM ====================

void setFilter(int category, int platform, int day, int minute, int hours) {
    Filter& f = app->filter;
    f.category = category;
    f.platform = platform;
    f.when = When{day, minute};
    f.hours = (Filter::Hours)hours;
}
int searchRadius(double lat, double lon, double radiusKm) {
    app->hits = app->engine.search(lat, lon, radiusKm, app->filter);
    return putHits(app->hits);
}
int searchNearest(double lat, double lon, int k) {
    return putHits(app->engine.nearest(lat, lon, (size_t)k, app->filter));
}
// Gợi ý tên bằng cây Trie, quán gần hơn đứng trước. Trả về tổng số quán khớp.
int suggestNames(int textSize, double lat, double lon, int limit) {
    DynamicArray<Hit> all = app->engine.measure(lat, lon, app->engine.findByPrefix(textAt(0, textSize)));
    putHits(app->engine.top(all, (size_t)limit, false));
    return (int)all.size();
}
int findText(int textSize) { return putIds(app->engine.findByText(textAt(0, textSize))); }
int findCode(int textSize) { return app->engine.findByCode(textAt(0, textSize)); }

// ==================== SẮP XẾP ====================

// K quán đứng đầu trong kết quả tìm theo bán kính gần nhất
int topHits(int k, int byRating) { return putHits(app->engine.top(app->hits, (size_t)k, byRating != 0)); }
int listNames(int from, int count) { return putIds(app->engine.page(from, count)); }

// ==================== CHỌN NGẪU NHIÊN ====================

int sampleHits(int n, double seed) {
    Random random((unsigned long long)seed);
    return putHits(app->engine.sample(app->hits, (size_t)n, random));
}
void wheelClear() { app->wheel = RouletteWheel(); }
void wheelAdd(double rating, double distance) { app->wheel.add(rouletteWeight(rating, distance)); }
double wheelChance(int i) { return app->wheel.chance((size_t)i); }
int wheelPick(double spin) { return (int)app->wheel.pick(spin); }

// ==================== ĐỒ THỊ ====================

// Lộ trình qua "count" loại món a, b, c, d. output() = độ dài, độ dài cách tham lam, số đỉnh, số cạnh, các quán.
int planTour(double lat, double lon, double radiusKm, int count, int a, int b, int c, int d, int backHome) {
    const int order[4] = {a, b, c, d};
    DynamicArray<int> stages;
    for (int i = 0; i < count; ++i) stages.push_back(order[i]);
    Tour t = app->engine.tour(lat, lon, radiusKm, stages, backHome != 0, app->filter);
    app->out.clear();
    put(t.length);
    put(t.greedy);
    put(t.vertices);
    put(t.edges);
    for (int id : t.stops) put(id);
    return (int)t.stops.size();
}
// Khu nhiều quán trong kết quả tìm gần nhất. output() = với mỗi khu: số quán, vĩ độ, kinh độ, bán kính, quán ở giữa.
int findAreas(double gapKm, int minPlaces) {
    DynamicArray<Area> areas = app->engine.areas(app->hits, gapKm, (size_t)minPlaces);
    app->out.clear();
    for (const Area& a : areas) {
        put((double)a.places.size());
        put(a.lat);
        put(a.lon);
        put(a.radius);
        put(a.middle);
    }
    return (int)areas.size();
}

// ==================== SỐ LIỆU ====================

// Các đường chia của KD-Tree quanh người dùng. output() = với mỗi đường: hai đầu mút, trục, độ sâu.
int splitLines(double lat, double lon, double radiusKm, int maxDepth) {
    DynamicArray<SplitLine> lines = app->engine.tree().splitLines(BoundingBox(lat, lon, radiusKm), maxDepth);
    app->out.clear();
    for (const SplitLine& l : lines) {
        put(l.from[0]);
        put(l.from[1]);
        put(l.to[0]);
        put(l.to[1]);
        put(l.axis);
        put(l.depth);
    }
    return (int)lines.size();
}
double distanceKm(double lat1, double lon1, double lat2, double lon2) { return haversine(lat1, lon1, lat2, lon2); }
int placeCount() { return app->engine.size(); }
int undoCount() { return app->engine.undoCount(); }
int closedCount() { return app->engine.closedCount; }
int guessCount() { return app->engine.guessCount; }
int visitedCount() { return app->engine.tree().visited; }
int treeHeight() { return app->engine.tree().height(); }
int avlHeight() { return app->engine.names().height(); }
int trieNodes() { return app->engine.words().nodeCount(); }

// ==================== ĐO TỐC ĐỘ ====================

void prepareSearchTest(int n, int queries, int seed) {
    delete app->searchTest;
    app->searchTest = new SearchTest(n, queries, (unsigned)seed);
    app->searchTest->buildTree();
}
void runTreeSearch() { app->searchTest->runTree(); }
void runLinearSearch() { app->searchTest->runLinear(); }
double averageFound() { return app->searchTest->found; }
double averageVisited() { return app->searchTest->visited; }

void prepareSortTest(int n, int order, int seed) {
    delete app->sortTest;
    app->sortTest = new SortTest(n, (SortTest::Order)order, (unsigned)seed);
}
void resetSortTest() { app->sortTest->reset(); }
void runSortTest(int algorithm) { app->sortTest->run((SortTest::Algorithm)algorithm); }
int isSorted() { return app->sortTest->sorted(); }

}
#pragma GCC visibility pop
