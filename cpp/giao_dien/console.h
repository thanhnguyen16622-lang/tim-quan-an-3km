// Menu Console.
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>
#include <vector>
#include "../nghiep_vu/benchmark.h"
#include "../nghiep_vu/service.h"
#include "map_export.h"
#include "platform.h"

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
                    if (c == "1") changePlace();
                    else if (c == "2") search();
                    else if (c == "3") spin();
                    else if (c == "4") changeTime();
                    else if (c == "5") add();
                    else if (c == "6") update();
                    else if (c == "7") remove();
                    else if (c == "8") undo();
                    else if (c == "9") showHistory();
                    else if (c == "10") {
                        runBenchmark("output/ket_qua_do.csv");
                        std::cout << "Đã lưu output/ket_qua_do.csv\n";
                    }
                    else if (c == "11") reload();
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
    struct Query { double radius; When when; std::string text; std::vector<Found> items; };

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
        std::cout << "\n================ TÌM QUÁN ĂN QUANH BẠN ================\n"
                  << " Vị trí: " << here_.name << " (" << fixed(here_.lat, 4) << ", " << fixed(here_.lon, 4) << ")\n"
                  << " Giờ ăn: " << (minute_ < 0 ? "bây giờ, " : "đã chọn, ") << clockText(eatTime().minute)
                  << (knownOnly_ ? " (bỏ quán chỉ có giờ ước tính)" : "") << "\n"
                  << " Dữ liệu: " << s_.size() << " quán có thật tại TP.HCM | Hoàn tác được: " << s_.undoCount() << "\n"
                  << "-------------------------------------------------------\n"
                  << " 1. Đổi vị trí của tôi       7. Xóa quán\n"
                  << " 2. Tìm quán (Top-K)         8. Hoàn tác (Undo)\n"
                  << " 3. Quay chọn quán           9. Xem lịch sử\n"
                  << " 4. Đổi giờ ăn              10. Đo hiệu năng KD-Tree\n"
                  << " 5. Thêm quán               11. Nạp lại dữ liệu gốc\n"
                  << " 6. Cập nhật quán            0. Thoát\n"
                  << "=======================================================\n";
    }
    static void printTable(const std::vector<Found>& rows, int day) {
        std::cout << "\n" << pad("STT", 5) << pad("Tên quán", 36) << pad("Loại món", 16) << pad("Km", 6)
                  << pad("Giờ mở cửa", 27) << "Địa chỉ\n" << std::string(118, '-') << "\n";
        for (size_t i = 0; i < rows.size(); ++i) {
            const Restaurant& r = *rows[i].r;
            std::cout << pad(std::to_string(i + 1), 5) << pad(r.name, 36) << pad(r.category, 16)
                      << pad(fixed(rows[i].distance, 2), 6) << pad(hoursText(r, day), 27) << pad(r.addr, 40) << "\n";
        }
        std::cout << "Giờ có dấu ~ là ước tính từ các quán cùng chuỗi hoặc cùng loại món.\n";
    }
    static void printDetail(const Found& f, int day) {
        const Restaurant& r = *f.r;
        std::cout << "    " << r.category << " | " << ratingText(r) << " | cách " << fixed(f.distance, 2) << " km"
                  << (r.priceMax ? " | giá " + r.priceText() : "") << "\n    Mở cửa: " << hoursText(r, day)
                  << (r.week.known && !r.hoursSrc.empty() ? " (nguồn: " + r.hoursSrc + ")" : "") << "\n";
        if (!r.addr.empty()) std::cout << "    Địa chỉ: " << r.addr << "\n";
        if (!r.platforms.empty()) std::cout << "    Có trên: " << r.platformText() << "\n";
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

    // ---------- Tìm kiếm ----------
    Query ask() {
        Query q;
        q.radius = askNumber("Bán kính km [Enter = 3]: ", 0.1, 50, 3.0);
        int c = askChoice("Loại món:", allCategories(), true);
        int p = askChoice("Có trên nền tảng (chỉ tính quán bạn đã đánh dấu):", allPlatforms(), true);
        std::string cat = c < 0 ? "" : allCategories()[c], pf = p < 0 ? "" : allPlatforms()[p];
        q.when = eatTime();
        q.items = s_.search(here_.lat, here_.lon, q.radius, cat, pf, &q.when, knownOnly_);
        q.text = (cat.empty() ? "Tất cả món" : cat) + ", " + (pf.empty() ? "mọi nền tảng" : pf) + ", lúc " + clockText(q.when.minute);
        if (q.items.empty() && s_.closedCount == 0 && !pf.empty())
            std::cout << "Quanh đây chưa có quán nào được đánh dấu có trên " << pf << ". Dùng chức năng 6 để đánh dấu.\n";
        else if (q.items.empty() && s_.closedCount == 0)
            std::cout << "Không có quán phù hợp. Hãy tăng bán kính hoặc bỏ bớt bộ lọc.\n";
        else if (q.items.empty())
            std::cout << "Không có quán nào mở cửa lúc " << clockText(q.when.minute) << " (đã ẩn " << s_.closedCount
                      << " quán đóng cửa). Hãy đổi giờ ăn hoặc tăng bán kính.\n";
        return q;
    }
    void log(const std::string& kind, const Query& q, const std::string& detail) {
        s_.log(kind, here_.lat, here_.lon, q.radius, q.text + ": " + detail);
    }
    void exportFiles(const Query& q, const std::string& pickId = "") {
        if (!yes("Xuất bản đồ HTML và CSV?")) return;
        exportMap("output/ban_do_quan_an.html", here_.lat, here_.lon, q.radius, q.items, q.text, pickId, q.when.day);
        std::cout << "Đã lưu output/ban_do_quan_an.html\n";
        if (interactive()) openMap();
        exportCsv("output/ket_qua.csv", q.items, q.when.day);
        std::cout << "Đã lưu output/ket_qua.csv\n";
    }

    void search() {
        Query q = ask();
        size_t visited = s_.visited(), closed = s_.closedCount, guessed = knownOnly_ ? 0 : s_.guessCount;
        log("Tìm kiếm", q, std::to_string(q.items.size()) + " quán");
        if (q.items.empty()) return;
        bool byRating = askChoice("Sắp xếp theo:", {"Gần nhất", "Điểm cao nhất"}) == 1;
        size_t k = (size_t)askNumber("Lấy bao nhiêu quán [Enter = 10]: ", 1, 5000, 10.0, true);
        std::vector<Found> rows = topK(q.items, k, byRating);
        printTable(rows, q.when.day);
        std::cout << "Hiển thị " << rows.size() << "/" << q.items.size() << " quán mở cửa lúc " << clockText(q.when.minute)
                  << " (" << guessed << " quán tính theo giờ ước tính). Đã ẩn " << closed << " quán đóng cửa.\n"
                  << "KD-Tree đã xét " << visited << " trong " << s_.treeSize() << " quán.\n";
        exportFiles(q);
    }

    // ---------- Vòng quay ----------
    void spin() {
        Query q = ask();
        if (q.items.empty()) return;
        bool random = askChoice("Đưa lên vòng quay:", {"10 quán gần nhất", "10 quán ngẫu nhiên"}) == 1;
        std::vector<Found> wheel = random ? s_.sample(q.items, 10) : topK(q.items, 10, false);
        double total = 0;
        for (const auto& f : wheel) total += rouletteWeight(f);
        std::cout << "\nMỗi quán chiếm một phần vòng quay, quán gần và điểm cao có phần rộng hơn:\n";
        for (const auto& f : wheel) {
            double p = rouletteWeight(f) / total;
            std::cout << "  " << pad(f.r->name, 36) << pad(std::string((size_t)(p * 60 + 0.5), '#'), 32) << fixed(p * 100, 1) << "%\n";
        }
        std::string id;
        do {
            Pick p = s_.suggest(wheel);  // chọn quán trúng trước, hiệu ứng quay dừng đúng quán đó
            animate(wheel, p.index);
            const Found& f = wheel[p.index];
            id = f.r->id;
            std::cout << "\n>>> Hôm nay ăn: " << f.r->name << "\n";
            printDetail(f, q.when.day);
            std::cout << "    Xác suất trúng: " << fixed(p.probability * 100, 1) << "% trong " << wheel.size() << " quán\n";
            log("Vòng quay", q, f.r->name);
        } while (yes("Quay lại lần nữa?"));
        exportFiles(q, id);
    }
    // Tên các quán chạy qua, chậm dần rồi dừng ở quán trúng
    static void animate(const std::vector<Found>& wheel, size_t win) {
        if (!interactive()) return;
        const int steps = 34;
        size_t n = wheel.size();
        std::cout << "\n";
        for (int i = steps; i >= 0; --i) {
            size_t at = (win + n * (steps / n + 1) - (size_t)i) % n;
            std::cout << "\r  >> " << pad(wheel[at].r->name, 40) << std::flush;
            double t = 1.0 - (double)i / steps;
            pauseMs(50 + (int)(400 * t * t * t));
        }
        std::cout << "\n";
    }

    // ---------- Quản lý ----------
    RestaurantPtr pickRestaurant() {
        std::string t = readLine("Nhập một phần tên quán: ");
        std::vector<Found> found;
        for (const auto& r : s_.findByName(t)) found.push_back(Found{haversine(here_.lat, here_.lon, r->lat, r->lon), r});
        if (found.empty()) {
            std::cout << "Không tìm thấy quán.\n";
            return nullptr;
        }
        std::vector<Found> shown = topK(found, 15, false);
        if (found.size() > shown.size())
            std::cout << "Có " << found.size() << " quán khớp, hiển thị 15 quán gần bạn nhất.\n";
        std::vector<std::string> labels;
        for (const auto& f : shown)
            labels.push_back(f.r->name + " (" + fixed(f.distance, 2) + " km" + (f.r->addr.empty() ? "" : ", " + f.r->addr) + ")");
        return shown[askChoice("Chọn quán:", labels)].r;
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
        std::cout << "Quán có trên (đang lưu: " << (r.platforms.empty() ? "chưa đánh dấu" : r.platformText()) << ")\n";
        if (!yes("Đánh dấu lại?")) return;
        r.platforms.clear();
        for (const auto& p : allPlatforms()) if (yes("  " + p)) r.platforms.push_back(p);
    }
    void add() {
        Restaurant r;
        r.name = readLine("Tên quán: ");
        if (r.name.empty()) throw std::invalid_argument("Tên quán không được để trống");
        r.category = allCategories()[askChoice("Loại món:", allCategories())];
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
        RestaurantPtr old = pickRestaurant();
        if (!old) return;
        Restaurant r = *old;
        std::cout << "Nhấn Enter để giữ nguyên giá trị cũ.\n";
        r.rating = askNumber("Điểm [" + ratingText(r) + "]: ", 0, 5, r.rating);
        askPrice(r);
        askHours(r);
        askPlatforms(r);
        s_.update(r);
        std::cout << "Đã cập nhật.\n";
    }
    void remove() {
        RestaurantPtr r = pickRestaurant();
        if (r && yes("Xóa quán " + r->name + "?")) {
            s_.remove(r->id);
            std::cout << "Đã xóa. Chọn 8 nếu muốn hoàn tác.\n";
        }
    }
    void undo() {
        std::string t = s_.undo();
        std::cout << (t.empty() ? "Không có thao tác nào để hoàn tác." : t) << "\n";
    }
    void showHistory() const {
        std::vector<HistoryEntry> list = s_.history(20);
        if (list.empty()) std::cout << "Chưa có lịch sử.\n";
        for (const auto& h : list)
            std::cout << h.time << "  " << pad(h.kind, 11) << "(" << fixed(h.lat, 4) << ", " << fixed(h.lon, 4)
                      << ") " << Json::numberText(h.radius) << " km | " << h.detail << "\n";
    }
    void reload() {
        if (!yes("Mọi quán đã thêm/xóa/sửa sẽ mất và không hoàn tác được. Tiếp tục?")) return;
        s_.reloadSources();
        for (const auto& x : s_.loader.stats) std::cout << "  " << x.first << ": " << x.second << "\n";
        for (const auto& e : s_.loader.errors) std::cout << "Cảnh báo: " << e << "\n";
    }
};
