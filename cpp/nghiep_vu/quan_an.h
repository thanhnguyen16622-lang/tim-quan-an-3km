// Lớp Restaurant: đầy đủ thông tin của một quán ăn sau khi đã chuẩn hóa.
#pragma once
#include <stdexcept>
#include <string>
#include <vector>
#include "loi_tim_quan.h"
#include "xu_ly_chuoi.h"

struct Restaurant {
    std::string id, name, addr;
    int category = CATEGORY_COUNT - 1;  // số thứ tự loại món, mặc định là "Khác"
    unsigned platforms = 0;             // bit thứ i bằng 1: quán có trên nền tảng thứ i
    double lat = 0, lon = 0;
    double rating = -1;                 // 0 - 5; -1 = chưa có điểm
    int priceMin = 0, priceMax = 0;     // đồng; 0 = chưa rõ giá
    std::string hours, hoursSrc;        // giờ mở cửa dạng chữ và nguồn của giờ đó
    Week week;                          // lịch đọc từ "hours"
    Week guess;                         // lịch ước tính, chỉ có khi chưa rõ giờ; không lưu ra tệp

    bool hasRating() const { return rating >= 0; }
    const char* categoryText() const { return categoryName(category); }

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

    std::string priceText() const {
        if (priceMax == 0) return "";
        return std::to_string(priceMin / 1000) + "k-" + std::to_string(priceMax / 1000) + "k";
    }
    std::string platformText(const std::string& sep = ", ") const {
        std::string s;
        for (int i = 0; i < PLATFORM_COUNT; ++i)
            if (platforms >> i & 1) s += (s.empty() ? "" : sep) + platformName(i);
        return s;
    }

    // Phần thông tin mà lõi tìm quán cần
    Place toPlace() const {
        Place p;
        p.code = toText(id);
        p.name = toText(normalize(name));
        p.lat = lat;
        p.lon = lon;
        p.rating = rating;
        p.category = category;
        p.platforms = platforms;
        p.guessed = !week.known;
        p.week = week.known ? week : guess;
        return p;
    }
};
