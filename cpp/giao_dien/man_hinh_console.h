// Màn hình Console: menu, nhập liệu, hiển thị kết quả.
#pragma once
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>
#include <vector>
#include "../nghiep_vu/dich_vu.h"
#include "../nghiep_vu/do_toc_do.h"
#include "he_dieu_hanh.h"
#include "xuat_ban_do.h"

class ConsoleApp {
public:
    explicit ConsoleApp(RestaurantService& s) : s_(s), minute_(-1), knownOnly_(false) { here_ = places()[0]; }

    void run() {
        for (const auto& e : s_.loader.errors) std::cout << "Cảnh báo: " << e << "\n";
        try {
            while (true) {
                printMenu();
                std::string c = readLine("Chọn chức năng: ");
                if (c == "0") break;
                try {
                    if (c == "1") searchRadius();
                    else if (c == "2") searchNearest();
                    else if (c == "3") searchName();
                    else if (c == "4") compareSearch();
                    else if (c == "5") listByName();
                    else if (c == "6") compareSort();
                    else if (c == "7") planTour();
                    else if (c == "8") showAreas();
                    else if (c == "9") spin();
                    else if (c == "10") add();
                    else if (c == "11") update();
                    else if (c == "12") remove();
                    else if (c == "13") undo();
                    else if (c == "14") changePlace();
                    else if (c == "15") changeTime();
                    else if (c == "16") showHistory();
                    else if (c == "17") reload();
                    else std::cout << "Không có chức năng này.\n";
                } catch (const std::exception& e) {
                    std::cout << "Lỗi: " << e.what() << "\n";
                }
            }
        } catch (const EndOfInput&) {
        }
        std::cout << "\nTạm biệt!\n";
    }

private:
    struct Place { std::string name; double lat, lon; };
    struct Query { double radius; Filter filter; std::string text; DynamicArray<Hit> items; };

    RestaurantService& s_;
    Place here_;
    int minute_;      // giờ ăn người dùng chọn (phút trong ngày), -1 = bây giờ
    bool knownOnly_;  // bỏ các quán chỉ có giờ ước tính

    static std::vector<Place> places() {
        return {{"ĐH Công nghệ Kỹ thuật TP.HCM", 10.8506, 106.7719},
                {"Khu vực chợ Thủ Đức", 10.8497, 106.7537},
                {"Khu vực Làng Đại học", 10.8752, 106.8007},
                {"Chợ Bến Thành", 10.7725, 106.698},
                {"ĐH Bách Khoa (cơ sở Lý Thường Kiệt)", 10.7732, 106.6597},
                {"Landmark 81", 10.795, 106.7218}};
    }
    When eatTime() const {
        When t = vietnamNow();
        if (minute_ >= 0) t.minute = minute_;
        return t;
    }
    static std::vector<std::string> allCategories() {
        std::vector<std::string> v;
        for (int i = 0; i < CATEGORY_COUNT; ++i) v.push_back(categoryName(i));
        return v;
    }
    static std::vector<std::string> allPlatforms() {
        std::vector<std::string> v;
        for (int i = 0; i < PLATFORM_COUNT; ++i) v.push_back(platformName(i));
        return v;
    }

    // ---------- Nhập liệu ----------
    static bool parseNumber(std::string t, double& out) {
        for (char& c : t) if (c == ',') c = '.';
        char* end = nullptr;
        out = std::strtod(t.c_str(), &end);
        return !t.empty() && *end == 0;
    }
    // def: giá trị khi nhấn Enter (nullptr = bắt buộc nhập)
    static double askNumber(const std::string& prompt, double low, double high,
                            const double* def = nullptr, bool integer = false) {
        while (true) {
            std::string t = readLine(prompt);
            if (t.empty() && def) return *def;
            double x;
            if (!parseNumber(t, x) || (integer && x != std::floor(x)))
                std::cout << "  Vui lòng nhập một số" << (integer ? " nguyên" : "") << ".\n";
            else if (!(x >= low && x <= high))
                std::cout << "  Giá trị phải từ " << Json::numberText(low) << " đến " << Json::numberText(high) << ".\n";
            else return x;
        }
    }
    static double askNumber(const std::string& prompt, double low, double high, double def, bool integer = false) {
        return askNumber(prompt, low, high, &def, integer);
    }
    // Trả về vị trí được chọn, hoặc -1 nếu chọn "Tất cả"
    static int askChoice(const std::string& title, const std::vector<std::string>& options, bool allowAll = false) {
        std::cout << title << "\n";
        if (allowAll) std::cout << "  0. Tất cả\n";
        for (size_t i = 0; i < options.size(); ++i) std::cout << "  " << i + 1 << ". " << options[i] << "\n";
        double zero = 0;
        return (int)askNumber(allowAll ? "  Chọn số [Enter = tất cả]: " : "  Chọn số: ", allowAll ? 0 : 1,
                              (double)options.size(), allowAll ? &zero : nullptr, true) - 1;
    }
    static bool yes(const std::string& prompt) {
        std::string t = normalize(readLine(prompt + " (c/k): "));
        return t == "c" || t == "co" || t == "y";
    }

    // ---------- Hiển thị ----------
    // Canh cột theo số ký tự (không theo số byte UTF-8)
    static std::string pad(const std::string& s, size_t width) {
        std::vector<std::string> c = utf8Chars(s);
        std::string out;
        if (c.size() > width - 1) {
            for (size_t i = 0; i < width - 4; ++i) out += c[i];
            return out + "... ";
        }
        return s + std::string(width - c.size(), ' ');
    }
    static std::string fixed(double x, int digits) {
        char b[32];
        std::snprintf(b, sizeof b, "%.*f", digits, x);
        return b;
    }
    static std::string ratingText(const Restaurant& r) {
        return r.hasRating() ? fixed(r.rating, 1) + "/5" : "chưa có điểm";
    }
    void printMenu() const {
        const char* rows[][2] = {
            {"TÌM KIẾM", "SẮP XẾP"},
            {" 1. Quán trong bán kính (KD-Tree)", " 5. Danh sách quán A-Z (cây AVL)"},
            {" 2. K quán gần nhất (KD-Tree)", " 6. So 4 thuật toán sắp xếp"},
            {" 3. Quán theo tên (Trie, KMP)", "ĐỒ THỊ"},
            {" 4. So KD-Tree với tìm tuần tự", " 7. Lộ trình ăn uống (Dijkstra)"},
            {"QUẢN LÝ QUÁN", " 8. Khu nhiều quán (BFS)"},
            {"10. Thêm        11. Sửa", "CHỌN NGẪU NHIÊN"},
            {"12. Xóa         13. Hoàn tác (Stack)", " 9. Quay chọn quán (Roulette)"}};
        std::string line(78, '-'), wall(78, '=');
        std::cout << "\n" << wall << "\n QUÁN GẦN ĐÂY - Tìm quán ăn trong bán kính 3 km\n"
                  << " Thực hiện: Nguyễn Thành Nguyên, Ngô Phúc Khang\n" << line << "\n"
                  << " Vị trí:  " << here_.name << " (" << fixed(here_.lat, 4) << ", " << fixed(here_.lon, 4) << ")\n"
                  << " Giờ ăn:  " << (minute_ < 0 ? "bây giờ, " : "đã chọn, ") << clockText(eatTime().minute)
                  << (knownOnly_ ? " (bỏ quán chỉ có giờ ước tính)" : "") << "\n"
                  << " Dữ liệu: " << s_.size() << " quán có thật tại TP.HCM | Hoàn tác được: " << s_.engine.undoCount() << "\n"
                  << line << "\n";
        for (const auto& r : rows) std::cout << " " << pad(r[0], 41) << r[1] << "\n";
        std::cout << line << "\n 14. Đổi vị trí   15. Đổi giờ ăn   16. Lịch sử   17. Nạp lại dữ liệu gốc   0. Thoát\n"
                  << wall << "\n";
    }
    void printTable(const DynamicArray<Hit>& rows, int day) const {
        std::cout << "\n" << pad("STT", 5) << pad("Tên quán", 36) << pad("Loại món", 16) << pad("Km", 7)
                  << pad("Giờ mở cửa", 27) << "Địa chỉ\n" << std::string(119, '-') << "\n";
        for (size_t i = 0; i < rows.size(); ++i) {
            const Restaurant& r = s_.at(rows[i].id);
            std::cout << pad(std::to_string(i + 1), 5) << pad(r.name, 36) << pad(r.categoryText(), 16)
                      << pad(fixed(rows[i].distance, 2), 7) << pad(hoursText(r, day), 27) << pad(r.addr, 40) << "\n";
        }
        std::cout << "Giờ có dấu ~ là ước tính từ các quán cùng chuỗi hoặc cùng loại món.\n";
    }
    void printDetail(const Hit& h, int day) const {
        const Restaurant& r = s_.at(h.id);
        std::cout << "    " << r.categoryText() << " | " << ratingText(r) << " | cách " << fixed(h.distance, 2) << " km"
                  << (r.priceMax ? " | giá " + r.priceText() : "") << "\n    Mở cửa: " << hoursText(r, day)
                  << (r.week.known && !r.hoursSrc.empty() ? " (nguồn: " + r.hoursSrc + ")" : "") << "\n";
        if (!r.addr.empty()) std::cout << "    Địa chỉ: " << r.addr << "\n";
        if (r.platforms) std::cout << "    Có trên: " << r.platformText() << "\n";
    }

    // ---------- Vị trí, giờ ăn ----------
    void changePlace() {
        std::vector<std::string> names;
        for (const auto& p : places()) names.push_back(p.name);
        names.push_back("Tự nhập tọa độ");
        size_t i = (size_t)askChoice("Vị trí của bạn:", names);
        if (i < places().size()) {
            here_ = places()[i];
            return;
        }
        double lat = askNumber("  Vĩ độ (vd 10.8506): ", -90, 90);
        double lon = askNumber("  Kinh độ (vd 106.7719): ", -180, 180);
        here_ = Place{"Tọa độ tự nhập", lat, lon};
    }
    // "12:30", "12h30", "18h" hoặc "18" -> số phút trong ngày; -1 nếu không hợp lệ
    static int parseClock(const std::string& text) {
        std::string t = replaceAll(replaceAll(text, "h", ":"), " ", "");
        size_t colon = t.find(':');
        std::string h = t.substr(0, colon), m = colon == std::string::npos ? "" : t.substr(colon + 1);
        if (h.empty() || h.size() > 2 || m.size() > 2 || (h + m).find_first_not_of("0123456789") != std::string::npos) return -1;
        int minute = std::atoi(h.c_str()) * 60 + std::atoi(m.c_str());
        return std::atoi(h.c_str()) < 24 && std::atoi(m.c_str()) < 60 ? minute : -1;
    }
    static int askClock(const std::string& prompt) {  // -1 nếu nhấn Enter
        while (true) {
            std::string t = readLine(prompt);
            if (t.empty()) return -1;
            int m = parseClock(t);
            if (m >= 0) return m;
            std::cout << "  Nhập giờ dạng 18:30.\n";
        }
    }
    void changeTime() {
        minute_ = askClock("Giờ muốn ăn, ví dụ 12:00 [Enter = bây giờ]: ");
        knownOnly_ = yes("Bỏ các quán chỉ có giờ ước tính?");
    }

    // ==================== TÌM KIẾM ====================
    // Hỏi điều kiện lọc chung cho các chức năng tìm quán
    void askFilter(Query& q) {
        q.filter.category = askChoice("Loại món:", allCategories(), true);
        q.filter.platform = askChoice("Có trên nền tảng (chỉ tính quán bạn đã đánh dấu):", allPlatforms(), true);
        q.filter.when = eatTime();
        q.filter.hours = knownOnly_ ? Filter::KnownOnly : Filter::AnyHours;
        q.text = std::string(q.filter.category < 0 ? "Tất cả món" : categoryName(q.filter.category)) + ", " +
                 (q.filter.platform < 0 ? "mọi nền tảng" : platformName(q.filter.platform)) + ", lúc " + clockText(q.filter.when.minute);
    }
    Query ask() {
        Query q;
        q.radius = askNumber("Bán kính km [Enter = 3]: ", 0.1, 50, 3.0);
        askFilter(q);
        q.items = s_.engine.search(here_.lat, here_.lon, q.radius, q.filter);
        if (!q.items.empty()) return q;
        if (s_.engine.closedCount > 0)
            std::cout << "Không có quán nào mở cửa lúc " << clockText(q.filter.when.minute) << " (đã ẩn " << s_.engine.closedCount
                      << " quán đóng cửa). Hãy đổi giờ ăn hoặc tăng bán kính.\n";
        else if (q.filter.platform >= 0)
            std::cout << "Quanh đây chưa có quán nào được đánh dấu có trên " << platformName(q.filter.platform)
                      << ". Dùng chức năng 11 để đánh dấu.\n";
        else std::cout << "Không có quán phù hợp. Hãy tăng bán kính hoặc bỏ bớt bộ lọc.\n";
        return q;
    }
    void log(const std::string& kind, const Query& q, const std::string& detail) {
        s_.log(kind, here_.lat, here_.lon, q.radius, q.text + ": " + detail);
    }
    void exportFiles(const Query& q, const std::string& pickId = "") {
        if (!yes("Xuất bản đồ HTML và CSV?")) return;
        exportMap("output/ban_do_quan_an.html", here_.lat, here_.lon, q.radius, s_, q.items, q.text, pickId, q.filter.when.day);
        std::cout << "Đã lưu output/ban_do_quan_an.html\n";
        if (interactive()) openMap();
        exportCsv("output/ket_qua.csv", s_, q.items, q.filter.when.day);
        std::cout << "Đã lưu output/ket_qua.csv\n";
    }

    void searchRadius() {
        Query q = ask();
        int visited = s_.engine.tree().visited, closed = s_.engine.closedCount, guessed = knownOnly_ ? 0 : s_.engine.guessCount;
        log("Bán kính", q, std::to_string(q.items.size()) + " quán");
        if (q.items.empty()) return;
        bool byRating = askChoice("Sắp xếp theo:", {"Gần nhất", "Điểm cao nhất"}) == 1;
        size_t k = (size_t)askNumber("Lấy bao nhiêu quán [Enter = 10]: ", 1, 5000, 10.0, true);
        DynamicArray<Hit> rows = s_.engine.top(q.items, k, byRating);
        printTable(rows, q.filter.when.day);
        std::cout << "Hiển thị " << rows.size() << "/" << q.items.size() << " quán mở cửa lúc " << clockText(q.filter.when.minute)
                  << " (" << guessed << " quán tính theo giờ ước tính). Đã ẩn " << closed << " quán đóng cửa.\n"
                  << "KD-Tree đã xét " << visited << " trong " << s_.size() << " quán.\n";
        exportFiles(q);
    }
    void searchNearest() {
        Query q;
        q.radius = 0;
        askFilter(q);
        size_t k = (size_t)askNumber("Lấy bao nhiêu quán [Enter = 10]: ", 1, 500, 10.0, true);
        q.items = s_.engine.nearest(here_.lat, here_.lon, k, q.filter);
        int visited = s_.engine.tree().visited;
        log("Gần nhất", q, std::to_string(q.items.size()) + " quán");
        if (q.items.empty()) {
            std::cout << "Cả thành phố không có quán nào phù hợp lúc " << clockText(q.filter.when.minute) << ".\n";
            return;
        }
        printTable(q.items, q.filter.when.day);
        std::cout << q.items.size() << " quán gần nhất đang mở cửa, không giới hạn bán kính. KD-Tree đã xét " << visited
                  << " trong " << s_.size() << " quán.\n";
    }
    void searchName() {
        DynamicArray<Hit> found = askName();
        if (found.empty()) return;
        printTable(s_.engine.top(found, 15, false), eatTime().day);
        std::cout << "Có " << found.size() << " quán khớp" << (found.size() > 15 ? ", hiển thị 15 quán gần bạn nhất" : "") << ".\n";
    }
    // Hỏi tên và trả về các quán khớp kèm khoảng cách
    DynamicArray<Hit> askName() {
        std::string t = readLine("Nhập vài chữ trong tên quán: ");
        DynamicArray<Hit> found = s_.engine.measure(here_.lat, here_.lon, s_.findByName(t));
        if (found.empty()) std::cout << "Không tìm thấy quán.\n";
        return found;
    }

    // ==================== SẮP XẾP ====================
    void listByName() {
        const int perPage = 20, total = s_.engine.size();
        for (int from = 0; from < total;) {
            DynamicArray<int> ids = s_.engine.page(from, perPage);
            printTable(s_.engine.measure(here_.lat, here_.lon, ids), eatTime().day);
            from += (int)ids.size();
            std::cout << "Quán " << from - (int)ids.size() + 1 << "-" << from << " trong " << total
                      << ", theo tên không dấu. Cây AVL cao " << s_.engine.names().height() << " tầng.\n";
            if (from >= total) return;
            double page = askNumber("Trang cần xem [Enter = trang sau, 0 = thôi]: ", 0, (total + perPage - 1) / perPage,
                                    from / perPage + 1, true);
            if (page == 0) return;
            from = ((int)page - 1) * perPage;
        }
    }

    // ==================== ĐỒ THỊ ====================
    void planTour() {
        Filter f;
        f.when = eatTime();
        f.hours = knownOnly_ ? Filter::KnownOnly : Filter::AnyHours;
        double radius = askNumber("Các quán trong bán kính km [Enter = 3]: ", 0.1, 10, 3.0);
        int count = (int)askNumber("Muốn ghé mấy quán (2-4) [Enter = 2]: ", 2, 4, 2.0, true);
        DynamicArray<int> stages;
        std::vector<std::string> names = allCategories();
        std::string text;
        for (int i = 0; i < count; ++i) {
            int c = askChoice("Chặng " + std::to_string(i + 1) + ", loại món (mỗi chặng một loại khác nhau):", names);
            for (int old : stages) if (old == c) throw std::invalid_argument("Loại món này đã có ở chặng trước");
            stages.push_back(c);
            text += (i ? " -> " : "") + names[(size_t)c];
        }
        bool back = yes("Tính cả đường quay về?");
        Tour t = s_.engine.tour(here_.lat, here_.lon, radius, stages, back, f);
        if (t.stops.empty()) {
            std::cout << "Trong " << fixed(radius, 1) << " km không có đủ quán đang mở cho các chặng này.\n";
            return;
        }
        std::cout << "\nLỘ TRÌNH NGẮN NHẤT: " << fixed(t.length, 2) << " km (đường chim bay)\n  Xuất phát: " << here_.name << "\n";
        double lat = here_.lat, lon = here_.lon;
        for (size_t i = 0; i < t.stops.size(); ++i) {
            const Restaurant& r = s_.at(t.stops[i]);
            std::cout << "  " << i + 1 << ". +" << fixed(haversine(lat, lon, r.lat, r.lon), 2) << " km  " << r.name << " ("
                      << r.categoryText() << ", " << hoursText(r, f.when.day) << ")" << (r.addr.empty() ? "" : ", " + r.addr) << "\n";
            lat = r.lat;
            lon = r.lon;
        }
        if (back) std::cout << "     +" << fixed(haversine(lat, lon, here_.lat, here_.lon), 2) << " km  quay về\n";
        std::cout << "Nếu chặng nào cũng chọn quán gần nhất: " << fixed(t.greedy, 2) << " km"
                  << (t.greedy - t.length > 0.005 ? ", dài hơn " + fixed((t.greedy - t.length) * 1000, 0) + " m" : ", bằng nhau") << ".\n"
                  << "Dijkstra chạy trên đồ thị " << t.vertices << " đỉnh, " << t.edges << " cạnh.\n";
        s_.log("Lộ trình", here_.lat, here_.lon, radius, text + ": " + fixed(t.length, 2) + " km");
    }
    void showAreas() {
        Query q = ask();
        if (q.items.empty()) return;
        DynamicArray<Area> areas = s_.engine.areas(q.items, 0.05, 3);
        if (areas.empty()) {
            std::cout << "Không có chỗ nào có từ 3 quán nằm sát nhau.\n";
            return;
        }
        std::cout << "\n" << pad("Khu", 5) << pad("Số quán", 9) << pad("Cách bạn", 10) << pad("Rộng", 8) << "Quanh quán\n"
                  << std::string(100, '-') << "\n";
        for (size_t i = 0; i < areas.size() && i < 10; ++i) {
            const Area& a = areas[i];
            const Restaurant& m = s_.at(a.middle);
            std::cout << pad(std::to_string(i + 1), 5) << pad(std::to_string(a.places.size()), 9)
                      << pad(fixed(haversine(here_.lat, here_.lon, a.lat, a.lon), 2) + " km", 10)
                      << pad(fixed(a.radius * 1000, 0) + " m", 8) << m.name << (m.addr.empty() ? "" : ", " + m.addr) << "\n";
        }
        std::cout << "Có " << areas.size() << " khu từ 3 quán trở lên; hai quán liền nhau trong khu cách nhau không quá 50 m.\n";
        log("Khu nhiều quán", q, std::to_string(areas.size()) + " khu");
    }

    // ==================== SO TỐC ĐỘ ====================
    // Thời gian chạy (micro giây), lấy lần nhanh nhất trong nhiều lần để bớt nhiễu
    template <class Run, class Reset>
    static double timeOf(const Run& run, const Reset& reset, int times) {
        typedef std::chrono::steady_clock Clock;
        double best = 1e300;
        for (int i = 0; i < times; ++i) {
            reset();
            Clock::time_point t = Clock::now();
            run();
            best = (std::min)(best, std::chrono::duration<double, std::micro>(Clock::now() - t).count());
        }
        return best;
    }
    void compareSearch() {
        const int queries = 200;
        std::string csv = "\xEF\xBB\xBF" "N,Dựng cây (us),KD-Tree (us),Tuần tự (us),Nhanh hơn (lần),Nút thăm TB,Kết quả TB\r\n";
        std::printf("\nTìm quán trong 3 km, trung bình %d truy vấn, vùng khoảng 40 x 40 km (us = micro giây)\n", queries);
        std::printf("     N | Dựng cây us | KD-Tree us | Tuần tự us | Nhanh hơn | Nút thăm | Kết quả k\n");
        for (int n : {1000, 2000, 5000, 10000}) {
            SearchTest test(n, queries, 42);
            auto none = []() {};
            double build = timeOf([&]() { test.buildTree(); }, none, 5);
            double linear = timeOf([&]() { test.runLinear(); }, none, 5) / queries, found = test.found;
            double tree = timeOf([&]() { test.runTree(); }, none, 5) / queries;
            if (found != test.found) throw std::runtime_error("Hai cách tìm cho kết quả khác nhau");
            std::printf("%6d | %11.1f | %10.2f | %10.2f | %8.1fx | %8.1f | %9.1f\n", n, build, tree, linear, linear / tree, test.visited, found);
            char row[160];
            std::snprintf(row, sizeof row, "%d,%.1f,%.2f,%.2f,%.1f,%.1f,%.1f\r\n", n, build, tree, linear, linear / tree, test.visited, found);
            csv += row;
        }
        std::fflush(stdout);
        saveText("output/do_tim_kiem.csv", csv);
        std::cout << "Đã lưu output/do_tim_kiem.csv\n";
    }
    void compareSort() {
        const char* orders[] = {"ngẫu nhiên", "gần đúng thứ tự", "ngược thứ tự"};
        std::string csv = "\xEF\xBB\xBF" "N,Dữ liệu,Chèn (us),Trộn (us),Nhanh (us),Vun đống (us)\r\n";
        std::printf("\nXếp N quán theo khoảng cách (us = micro giây)\n");
        std::printf("     N | Dữ liệu         | Insertion Sort |  Merge Sort |  Quick Sort |   Heap Sort\n");
        for (int n : {1000, 5000, 20000})
            for (int order = 0; order < SortTest::ORDERS; ++order) {
                SortTest test(n, (SortTest::Order)order, 7);
                double us[SortTest::ALGORITHMS];
                for (int a = 0; a < SortTest::ALGORITHMS; ++a) {
                    us[a] = timeOf([&]() { test.run((SortTest::Algorithm)a); }, [&]() { test.reset(); }, n > 5000 && a == 0 ? 1 : 5);
                    if (!test.sorted()) throw std::runtime_error("Kết quả sắp xếp sai");
                }
                std::printf("%6d | %s| %14.1f | %11.1f | %11.1f | %11.1f\n", n, pad(orders[order], 16).c_str(), us[0], us[1], us[2], us[3]);
                char row[160];
                std::snprintf(row, sizeof row, "%d,%s,%.1f,%.1f,%.1f,%.1f\r\n", n, orders[order], us[0], us[1], us[2], us[3]);
                csv += row;
            }
        std::fflush(stdout);
        saveText("output/do_sap_xep.csv", csv);
        std::cout << "Đã lưu output/do_sap_xep.csv\n";
    }

    // ==================== CHỌN NGẪU NHIÊN ====================
    void spin() {
        Query q = ask();
        if (q.items.empty()) return;
        bool random = askChoice("Đưa lên vòng quay:", {"10 quán gần nhất", "10 quán ngẫu nhiên"}) == 1;
        DynamicArray<Hit> items = random ? s_.engine.sample(q.items, 10, s_.random) : s_.engine.top(q.items, 10, false);
        RouletteWheel wheel = s_.engine.wheel(items);
        std::cout << "\nMỗi quán chiếm một phần vòng quay, quán gần và điểm cao có phần rộng hơn:\n";
        for (size_t i = 0; i < items.size(); ++i) {
            double p = wheel.chance(i);
            std::cout << "  " << pad(s_.at(items[i].id).name, 36) << pad(std::string((size_t)(p * 60 + 0.5), '#'), 32) << fixed(p * 100, 1) << "%\n";
        }
        std::string id;
        do {
            size_t win = wheel.pick(s_.random.real());  // chọn quán trúng trước, hiệu ứng quay dừng đúng quán đó
            animate(items, win);
            id = s_.at(items[win].id).id;
            std::cout << "\n>>> Hôm nay ăn: " << s_.at(items[win].id).name << "\n";
            printDetail(items[win], q.filter.when.day);
            std::cout << "    Xác suất trúng: " << fixed(wheel.chance(win) * 100, 1) << "% trong " << items.size() << " quán\n";
            log("Vòng quay", q, s_.at(items[win].id).name);
        } while (yes("Quay lại lần nữa?"));
        exportFiles(q, id);
    }
    // Tên các quán chạy qua, chậm dần rồi dừng ở quán trúng
    void animate(const DynamicArray<Hit>& items, size_t win) const {
        if (!interactive()) return;
        const int steps = 34;
        size_t n = items.size();
        std::cout << "\n";
        for (int i = steps; i >= 0; --i) {
            size_t at = (win + n * (steps / n + 1) - (size_t)i) % n;
            std::cout << "\r  >> " << pad(s_.at(items[at].id).name, 40) << std::flush;
            double t = 1.0 - (double)i / steps;
            pauseMs(50 + (int)(400 * t * t * t));
        }
        std::cout << "\n";
    }

    // ==================== QUẢN LÝ QUÁN ====================
    // Tìm rồi chọn một quán; -1 nếu không tìm thấy
    int pickRestaurant() {
        DynamicArray<Hit> found = askName();
        if (found.empty()) return -1;
        DynamicArray<Hit> shown = s_.engine.top(found, 15, false);
        if (found.size() > shown.size())
            std::cout << "Có " << found.size() << " quán khớp, hiển thị 15 quán gần bạn nhất.\n";
        std::vector<std::string> labels;
        for (const Hit& h : shown) {
            const Restaurant& r = s_.at(h.id);
            labels.push_back(r.name + " (" + fixed(h.distance, 2) + " km" + (r.addr.empty() ? "" : ", " + r.addr) + ")");
        }
        return shown[(size_t)askChoice("Chọn quán:", labels)].id;
    }
    static void askPrice(Restaurant& r) {
        r.priceMin = (int)askNumber("Giá thấp nhất (đồng) [" + std::to_string(r.priceMin) + "]: ", 0, 1e8, (double)r.priceMin, true);
        int high = (std::max)(r.priceMin, r.priceMax);
        r.priceMax = (int)askNumber("Giá cao nhất (đồng) [" + std::to_string(high) + "]: ", r.priceMin, 1e8, (double)high, true);
    }
    static void askHours(Restaurant& r) {
        std::cout << "Giờ đang lưu: " << (r.hours.empty() ? "chưa rõ" : r.hours) << "\n";
        while (true) {
            std::string t = readLine("Giờ mở cửa, ví dụ 07:00-22:00, Mo-Sa 07:00-14:00 hoặc 24/7 [Enter = giữ nguyên]: ");
            if (t.empty()) return;
            if (HoursParser::parse(t).known) {
                r.hours = t;
                r.hoursSrc = "bạn nhập";
                return;
            }
            std::cout << "  Không đọc được giờ này.\n";
        }
    }
    static void askPlatforms(Restaurant& r) {
        std::cout << "Quán có trên (đang lưu: " << (r.platforms ? r.platformText() : "chưa đánh dấu") << ")\n";
        if (!yes("Đánh dấu lại?")) return;
        r.platforms = 0;
        for (int i = 0; i < PLATFORM_COUNT; ++i) if (yes(std::string("  ") + platformName(i))) r.platforms |= 1u << i;
    }
    void add() {
        Restaurant r;
        r.name = readLine("Tên quán: ");
        if (r.name.empty()) throw std::invalid_argument("Tên quán không được để trống");
        r.category = askChoice("Loại món:", allCategories());
        r.addr = readLine("Địa chỉ [Enter = bỏ qua]: ");
        std::cout << "Tọa độ quán (Enter = vị trí hiện tại)\n";
        r.lat = askNumber("  Vĩ độ: ", -90, 90, here_.lat);
        r.lon = askNumber("  Kinh độ: ", -180, 180, here_.lon);
        r.rating = askNumber("Điểm bạn chấm 0-5 [Enter = chưa chấm]: ", 0, 5, -1.0);
        askPrice(r);
        askHours(r);
        askPlatforms(r);
        r.id = s_.newId();
        s_.add(r);
        std::cout << "Đã thêm " << r.name << ".\n";
    }
    void update() {
        int id = pickRestaurant();
        if (id < 0) return;
        Restaurant r = s_.at(id);
        std::cout << "Nhấn Enter để giữ nguyên giá trị cũ.\n";
        r.rating = askNumber("Điểm [" + ratingText(r) + "]: ", 0, 5, r.rating);
        askPrice(r);
        askHours(r);
        askPlatforms(r);
        s_.update(id, r);
        std::cout << "Đã cập nhật.\n";
    }
    void remove() {
        int id = pickRestaurant();
        if (id >= 0 && yes("Xóa quán " + s_.at(id).name + "?")) {
            s_.remove(id);
            std::cout << "Đã xóa. Chọn 13 nếu muốn hoàn tác.\n";
        }
    }
    void undo() {
        std::string t = s_.undo();
        std::cout << (t.empty() ? "Không có thao tác nào để hoàn tác." : t) << "\n";
    }
    void showHistory() const {
        DynamicArray<HistoryEntry> list = s_.history(20);
        if (list.empty()) std::cout << "Chưa có lịch sử.\n";
        for (const auto& h : list)
            std::cout << h.time << "  " << pad(h.kind, 16) << "(" << fixed(h.lat, 4) << ", " << fixed(h.lon, 4) << ") "
                      << (h.radius > 0 ? Json::numberText(h.radius) + " km" : "mọi bán kính") << " | " << h.detail << "\n";
    }
    void reload() {
        if (!yes("Mọi quán đã thêm/xóa/sửa sẽ mất và không hoàn tác được. Tiếp tục?")) return;
        s_.reloadSources();
        for (const auto& x : s_.loader.stats) std::cout << "  " << x.first << ": " << x.second << "\n";
        for (const auto& e : s_.loader.errors) std::cout << "Cảnh báo: " << e << "\n";
    }
};
