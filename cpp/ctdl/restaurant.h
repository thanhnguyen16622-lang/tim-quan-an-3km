// Lớp Restaurant: một quán ăn sau khi đã chuẩn hóa, và lịch mở cửa trong tuần.
#pragma once
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// Một ca mở cửa: [phút mở, phút đóng) tính từ 0 giờ; đóng sau nửa đêm thì phút đóng > 1440.
typedef std::pair<int, int> TimeRange;

// Lịch 7 ngày, thứ Hai = 0 ... Chủ nhật = 6. "known" = false nghĩa là chưa rõ giờ.
struct Week {
    bool known = false;
    std::vector<TimeRange> days[7];
};

// Thời điểm trong tuần
struct When {
    int day;     // 0..6
    int minute;  // 0..1439
};

struct Restaurant {
    std::string id, name, category, addr;
    double lat = 0, lon = 0;
    double rating = -1;                // 0 - 5; -1 = chưa có điểm
    int priceMin = 0, priceMax = 0;    // đồng; 0 = chưa rõ giá
    std::vector<std::string> platforms;
    std::string hours, hoursSrc;       // giờ mở cửa dạng chữ và nguồn của giờ đó
    Week week;                         // đọc từ "hours"
    Week guess;                        // giờ ước tính, chỉ có khi chưa rõ giờ; không lưu ra tệp

    bool hasRating() const { return rating >= 0; }

    void validate() const {
        // Viết dạng !(a <= x && x <= b) để loại luôn giá trị NaN
        if (name.empty()) throw std::invalid_argument("Tên quán không được để trống");
        if (!(lat >= -90 && lat <= 90) || !(lon >= -180 && lon <= 180))
            throw std::invalid_argument("Tọa độ không hợp lệ");
        if (rating != -1 && !(rating >= 0 && rating <= 5))
            throw std::invalid_argument("Điểm đánh giá phải từ 0 đến 5");
        if (priceMin < 0 || priceMax < priceMin)
            throw std::invalid_argument("Khoảng giá không hợp lệ");
    }

    // Quán có mở cửa vào thời điểm này không. Chưa rõ giờ thì dùng giờ ước tính.
    bool isOpenAt(const When& t) const {
        const Week& w = week.known ? week : guess;
        if (!w.known) return true;
        return within(w.days[t.day], t.minute) ||
               within(w.days[(t.day + 6) % 7], t.minute + 1440);  // ca mở từ tối hôm trước
    }

    bool hasPlatform(const std::string& p) const {
        for (const auto& x : platforms) if (x == p) return true;
        return false;
    }

    std::string priceText() const {
        if (priceMax == 0) return "";
        return std::to_string(priceMin / 1000) + "k-" + std::to_string(priceMax / 1000) + "k";
    }

    std::string platformText(const std::string& sep = ", ") const {
        std::string s;
        for (const auto& p : platforms) s += (s.empty() ? "" : sep) + p;
        return s;
    }

private:
    static bool within(const std::vector<TimeRange>& ranges, int minute) {
        for (const auto& r : ranges) if (r.first <= minute && minute < r.second) return true;
        return false;
    }
};

// Con trỏ dùng chung: cây, bảng băm và ngăn xếp cùng trỏ tới một quán, không sao chép.
// "const" nghĩa là muốn sửa thì phải tạo bản mới (giúp hoàn tác an toàn).
typedef std::shared_ptr<const Restaurant> RestaurantPtr;

// Một kết quả tìm kiếm: khoảng cách (km) và quán
struct Found {
    double distance;
    RestaurantPtr r;
};
